package com.pixsel.phototransfer;

import java.io.File;
import java.io.IOException;
import java.util.Locale;

/**
 * Transport-neutral local approval gate for exact Lab23 HID report payloads.
 * Transport callbacks must supply trusted observed connection state, never
 * values asserted by a peer. This class does not authenticate a radio link.
 */
public final class ApprovedReportBridge {
    public static final int OUTPUT_REPORT_ID = GameEndpoint.OUT;
    public static final int INPUT_ACK_ID = GameEndpoint.IN;
    public static final int REPORT_LENGTH = 36, ACK_LENGTH = 7;
    public enum Security {
        UNKNOWN, CLEAR, ENCRYPTED_UNBONDED, ENCRYPTED_BONDED,
        AUTHENTICATED_ENCRYPTED_BONDED
    }

    /** Opaque local connection lease; cannot be constructed by a transport peer. */
    public static final class Link {
        private final String peer;
        private final long session;
        private Link(String peer, long session) { this.peer = peer; this.session = session; }
    }

    private final GameEndpoint endpoint;
    private final long session;
    private Link active;
    private boolean approved;

    public ApprovedReportBridge(File inbox, int capacity, long configuredSession) {
        if (inbox == null || capacity < 1 || configuredSession < 1 || configuredSession > 0xffffffffL)
            throw new IllegalArgumentException("invalid bridge configuration");
        session = configuredSession;
        endpoint = new GameEndpoint(inbox, capacity, configuredSession);
    }
    private static String canonicalPeer(String peer) {
        return peer != null && peer.matches("(?i)[0-9a-f]{2}(:[0-9a-f]{2}){5}")
            ? peer.toUpperCase(Locale.ROOT) : null;
    }
    private static boolean secure(Security s) {
        return s == Security.ENCRYPTED_BONDED || s == Security.AUTHENTICATED_ENCRYPTED_BONDED;
    }
    private boolean current(Link link, String peer, long observedSession) {
        return link != null && link == active && observedSession == session
            && observedSession == link.session && link.peer.equals(canonicalPeer(peer));
    }

    /**
     * Called by the local transport on a new connected peer, not by the peer.
     * A new connection attempt revokes the previous connection lease and approval.
     */
    public synchronized Link open(String observedPeer, long observedSession) {
        active = null;
        approved = false;
        String peer = canonicalPeer(observedPeer);
        if (peer == null || observedSession != session) return null;
        active = new Link(peer, observedSession);
        return active;
    }

    /**
     * Called only after explicit local user approval of this exact connection,
     * peer address and configured session. Foreground and verified security are
     * mandatory now and on every report; no approval is persisted.
     */
    public synchronized boolean approve(Link link, String observedPeer, long observedSession,
                                        Security security, boolean foreground) {
        if (link == null || link != active) return false;
        approved = current(link, observedPeer, observedSession) && foreground && secure(security);
        return approved;
    }

    /** Revoke approval on loss of foreground, security/identity ambiguity or disconnect. */
    public synchronized void revoke(Link link) {
        if (link != null && link == active) {
            active = null;
            approved = false;
        }
    }

    /**
     * Accept only report 0x70, full 36-byte payload excluding report ID.
     * Return the historical 7-byte report 0x71 payload unchanged, or null
     * (no ACK). Storage exceptions propagate; caller must never manufacture an ACK.
     * No packet fragmentation/ACK transmission or GATT/HID I/O here.
     */
    public synchronized byte[] receive(Link link, String observedPeer, long observedSession,
                                      Security security, boolean foreground,
                                      int reportId, byte[] report) throws IOException {
        if (link == null || link != active || !approved) return null;
        if (!current(link, observedPeer, observedSession) || !foreground || !secure(security)) {
            // A live approved connection that no longer meets policy must be reopened.
            revoke(link);
            return null;
        }
        if (reportId != OUTPUT_REPORT_ID || report == null || report.length != REPORT_LENGTH) return null;
        byte[] copy = report.clone(); // take ownership before validation and journal insertion
        if (!GameEndpoint.valid(copy, session)) return null;
        byte[] ack = endpoint.receive(link.peer, copy);
        if (ack == null) return null;
        if (ack.length != ACK_LENGTH) throw new IOException("unexpected historical ACK size");
        return ack.clone();
    }
}
