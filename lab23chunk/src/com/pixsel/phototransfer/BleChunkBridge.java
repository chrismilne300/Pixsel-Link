package com.pixsel.phototransfer;

import java.io.File;
import java.io.IOException;
import java.util.Arrays;
import java.util.Locale;

/**
 * Private carrier experiment for ATT_MTU=23: three fixed 20-byte values contain
 * one exact legacy 36-byte report. The result remains an exact raw 7-byte ACK.
 * Not HOGP/GATT, not a security protocol, never calls a Bluetooth API.
 */
public final class BleChunkBridge {
    public static final int CHUNK_LENGTH=20, HEADER_LENGTH=8, DATA_LENGTH=12, CHUNKS=3;
    public static final int VERSION=1;
    public static final long MAX_AGE_MS=2000; // host-only policy; not a measured radio timing
    public static final int REPORT_ID=ApprovedReportBridge.OUTPUT_REPORT_ID;
    public static final int ACK_ID=ApprovedReportBridge.INPUT_ACK_ID;
    public static final class Link {
        private final ApprovedReportBridge.Link delegate;
        private final String peer;
        private Link(ApprovedReportBridge.Link delegate,String peer) { this.delegate=delegate;this.peer=peer; }
    }
    private final ApprovedReportBridge bridge;
    private final long session;
    private final byte[] partial=new byte[ApprovedReportBridge.REPORT_LENGTH];
    private Link active;
    private boolean approved;
    private long lastNow=-1, started=-1;
    private int next, seq;

    public BleChunkBridge(File inbox,int capacity,long session) {
        bridge=new ApprovedReportBridge(inbox,capacity,session);
        this.session=session;
    }
    private static String canonical(String peer) {
        return peer!=null&&peer.matches("(?i)[0-9a-f]{2}(:[0-9a-f]{2}){5}")?peer.toUpperCase(Locale.ROOT):null;
    }
    private static boolean secure(ApprovedReportBridge.Security security) {
        return security==ApprovedReportBridge.Security.ENCRYPTED_BONDED||
            security==ApprovedReportBridge.Security.AUTHENTICATED_ENCRYPTED_BONDED;
    }
    private boolean current(Link l,String peer,long observedSession) {
        return l!=null&&l==active&&l.peer.equals(canonical(peer))&&observedSession==session;
    }
    private void clear() {
        Arrays.fill(partial,(byte)0);next=0;seq=0;started=-1;
    }
    public synchronized Link open(String observedPeer,long observedSession) {
        active=null;approved=false;clear();lastNow=-1;
        ApprovedReportBridge.Link d=bridge.open(observedPeer,observedSession);
        if(d==null)return null;
        active=new Link(d,canonical(observedPeer));
        return active;
    }
    /** Call only from explicit local approval, not any packet or remote event. */
    public synchronized boolean approve(Link l,String observedPeer,long observedSession,
            ApprovedReportBridge.Security security,boolean foreground) {
        if(l==null||l!=active)return false;
        clear();
        if(!current(l,observedPeer,observedSession)||!secure(security)||!foreground){
            revoke(l);return false;
        }
        approved=bridge.approve(l.delegate,observedPeer,observedSession,security,foreground);
        if(!approved)revoke(l);
        return approved;
    }
    /** Revoke on disconnect, background, security change, or approval withdrawal. */
    public synchronized void revoke(Link l) {
        if(l==null||l!=active)return;
        bridge.revoke(l.delegate);active=null;approved=false;clear();lastNow=-1;
    }
    private static long num(byte[] b,int p) {return GameEndpoint.number(b,p);}
    private static int word(byte[] b,int p) {return GameEndpoint.word(b,p);}
    private static int u(byte b) {return b&255;}
    private static boolean same(byte[] a,int i,byte[] b,int j,int n) {
        for(int k=0;k<n;k++)if(a[i+k]!=b[j+k])return false;
        return true;
    }
    private boolean checkLink(Link l,String peer,long observedSession,
            ApprovedReportBridge.Security security,boolean foreground,long nowMs) {
        if(l==null||l!=active||!approved)return false;
        if(!current(l,peer,observedSession)||!secure(security)||!foreground||nowMs<0||nowMs<lastNow){
            revoke(l);return false;
        }
        lastNow=nowMs;
        if(next!=0&&nowMs-started>=MAX_AGE_MS)clear();
        return true;
    }
    /**
     * Optional local tick; clears expired partial even without incoming packets.
     * nowMs must be trusted local monotonic elapsed milliseconds, never wire data.
     */
    public synchronized void tick(Link l,String peer,long observedSession,
            ApprovedReportBridge.Security security,boolean foreground,long nowMs) {
        checkLink(l,peer,observedSession,security,foreground,nowMs);
    }
    /**
     * Call with locally observed metadata on every fragment. Never send an ACK
     * just for chunk receipt; only the historical endpoint supplies a terminal
     * report ACK. On storage exception, revoke and propagate, not fabricate ACK.
     */
    public synchronized byte[] receive(Link l,String peer,long observedSession,
            ApprovedReportBridge.Security security,boolean foreground,long nowMs,byte[] value)throws IOException {
        if(!checkLink(l,peer,observedSession,security,foreground,nowMs))return null;
        if(value==null||value.length!=CHUNK_LENGTH){clear();return null;}
        byte[] v=value.clone();
        int index=u(v[1])&15;
        if(u(v[0])!=REPORT_ID||(u(v[1])>>>4)!=VERSION||index>=CHUNKS||num(v,2)!=session){
            clear();return null;
        }
        int sequence=word(v,6);
        if(index==0){
            // A fresh start always replaces incomplete work, even same seq.
            clear();
            // Redundant identity and basic legacy format must match now.
            if(num(v,8)!=session||word(v,16)!=sequence||
                    v[12]!=0x50||v[13]!=0x4c||v[14]!=1)return null;
            started=nowMs;seq=sequence;next=1;
            System.arraycopy(v,HEADER_LENGTH,partial,0,DATA_LENGTH);
            return null;
        }
        if(next==0||seq!=sequence){clear();return null;}
        if(index==1&&next==2&&same(v,HEADER_LENGTH,partial,DATA_LENGTH,DATA_LENGTH))return null;
        if(index!=next){clear();return null;}
        System.arraycopy(v,HEADER_LENGTH,partial,index*DATA_LENGTH,DATA_LENGTH);
        if(++next!=CHUNKS)return null;
        byte[] report=partial.clone();clear();
        try {
            return bridge.receive(l.delegate,peer,observedSession,security,foreground,REPORT_ID,report);
        } catch(IOException e) {
            revoke(l);throw e;
        }
    }
    /** Emit fixed chunks from an already valid legacy frame. Does not transmit. */
    public static byte[][] split(byte[] report) {
        if(report==null||report.length!=ApprovedReportBridge.REPORT_LENGTH)
            throw new IllegalArgumentException("36-byte report required");
        byte[] r=report.clone();
        long session=num(r,0);
        if(session==0||!GameEndpoint.valid(r,session))throw new IllegalArgumentException("invalid legacy report");
        byte[][] chunks=new byte[CHUNKS][CHUNK_LENGTH];
        for(int i=0;i<CHUNKS;i++){
            byte[] v=chunks[i];v[0]=(byte)REPORT_ID;v[1]=(byte)((VERSION<<4)|i);
            System.arraycopy(r,0,v,2,4);System.arraycopy(r,8,v,6,2);
            System.arraycopy(r,i*DATA_LENGTH,v,HEADER_LENGTH,DATA_LENGTH);
        }
        return chunks;
    }
    /** Shape and correlation check only, never proof of authenticity/delivery. */
    public static boolean matchesAck(byte[] ack,long session,int sequence) {
        return ack!=null&&ack.length==ApprovedReportBridge.ACK_LENGTH&&session>=1&&session<=0xffffffffL&&
            sequence>=0&&sequence<=0xffff&&num(ack,0)==session&&word(ack,4)==sequence&&(ack[6]==2||ack[6]==3);
    }
}
