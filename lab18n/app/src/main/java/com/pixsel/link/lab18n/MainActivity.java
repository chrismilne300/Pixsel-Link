package com.pixsel.link.lab18n;
import android.Manifest;
import android.app.Activity;
import android.bluetooth.*;
import android.bluetooth.le.*;
import android.content.*;
import android.content.pm.PackageManager;
import android.os.*;
import android.widget.*;
import java.util.UUID;

public final class MainActivity extends Activity {
    private static final UUID PRIVATE=UUID.fromString("b6e11818-7b42-4f46-a1bc-18a800000001");
    private static UUID std(int n){return UUID.fromString(String.format(java.util.Locale.ROOT,"%08x-0000-1000-8000-00805f9b34fb",n));}
    private static final UUID HID=std(0x1812);
    private static final int REGISTER_MS=10000, SCAN_MS=30000, CONNECT_MS=120000;
    private final Handler ui=new Handler(Looper.getMainLooper());
    private final StringBuilder log=new StringBuilder();
    private BluetoothManager manager;
    private BluetoothGattServer server;
    private BluetoothLeAdvertiser advertiser;
    private AdvertiseCallback advCallback;
    private TextView output;
    private CheckBox isolated, pairGate;
    private Button start, transport, joint;
    private int generation, phase, mode;
    private final Profile.Session session=new Profile.Session();
    private boolean active, foreground, approved;
    private BluetoothDevice peer;
    private int mtu=23, ccc=0, control=1;
    private Button approve;
    private static final int ATT_AUTH=5, ATT_OFFSET=7, ATT_UNSUPPORTED=6, ATT_INVALID_LENGTH=13, ATT_NOT_READY=0x80;
    private static final UUID PRIVATE_VALUE=UUID.fromString("b6e11819-7b42-4f46-a1bc-18a800000001");
    private static final UUID CHALLENGE=UUID.fromString("b6e1181a-7b42-4f46-a1bc-18a800000001");
    private static final UUID RESPONSE=UUID.fromString("b6e1181b-7b42-4f46-a1bc-18a800000001");
    private void append(String s){log.append(SystemClock.elapsedRealtime()).append(" ms: ").append(s).append('\n');output.setText(log.toString());}
    private Button button(LinearLayout l,String label,Runnable r){Button b=new Button(this);b.setText(label);b.setAllCaps(false);b.setOnClickListener(v->r.run());l.addView(b);return b;}
    private boolean permitted(){return checkSelfPermission(Manifest.permission.BLUETOOTH_CONNECT)==PackageManager.PERMISSION_GRANTED && checkSelfPermission(Manifest.permission.BLUETOOTH_ADVERTISE)==PackageManager.PERMISSION_GRANTED;}
    @Override public void onCreate(Bundle state){
        super.onCreate(state);
        manager=getSystemService(BluetoothManager.class);
        ScrollView scroll=new ScrollView(this);
        LinearLayout l=new LinearLayout(this);l.setOrientation(LinearLayout.VERTICAL);
        int pad=(int)(16*getResources().getDisplayMetrics().density);l.setPadding(pad,pad,pad,pad);scroll.addView(l);setContentView(scroll);
        TextView title=new TextView(this);title.setTextSize(24);title.setText("Pixsel Link • Lab18N");l.addView(title);
        TextView info=new TextView(this);info.setText("Independent Windows diagnostic. Turn OFF Nomad/BlueRetro and unrelated Bluetooth accessories. Scan-only is nonconnectable. Run private data test only after confirming the PC saw the scan marker. Joint mode adds a neutral HID profile for separate testing only. Pairing may add one PC bond. No active controller notifications or firmware changes.");l.addView(info);
        isolated=new CheckBox(this);isolated.setText("Other Bluetooth accessories off/disconnected");l.addView(isolated);
        button(l,"Grant Nearby devices permission",()->{if(!permitted()) requestPermissions(new String[]{Manifest.permission.BLUETOOTH_CONNECT,Manifest.permission.BLUETOOTH_ADVERTISE},18);else append("Permissions already granted");});
        start=button(l,"1. Start scan-only (30 s)",()->begin(Profile.SCAN));
        pairGate=new CheckBox(this);pairGate.setText("PC scan passed; I explicitly permit a test connection/pairing");l.addView(pairGate);
        transport=button(l,"2. Private-only transport test (120 s)",()->begin(Profile.PRIVATE));
        joint=button(l,"3. Joint neutral HID diagnostic (120 s)",()->begin(Profile.JOINT));
        approve=button(l,"Approve connected test PC",()->{
            if(!active||peer==null){append("No connected peer");return;}
            if(!foreground||!pairGate.isChecked()){append("STOP: consent or foreground lost");cleanup("Peer not approved");return;}
            try{approved=true;approve.setEnabled(false);append("Peer explicitly approved; bonded="+(peer.getBondState()==BluetoothDevice.BOND_BONDED));}
            catch(RuntimeException e){cleanup("Approval exception: "+e.getClass().getSimpleName());}
        });approve.setEnabled(false);
        button(l,"Stop and clean up",()->cleanup("Stopped by user"));
        button(l,"Copy diagnostic log",()->getSystemService(ClipboardManager.class).setPrimaryClip(ClipData.newPlainText("Lab18N",log.toString())));
        output=new TextView(this);output.setTextSize(13);output.setTypeface(android.graphics.Typeface.MONOSPACE);output.setTextIsSelectable(true);l.addView(output);
        append("Android API "+Build.VERSION.SDK_INT+"; model "+Build.MODEL);
        append("Markers 18 0C scan-only, 18 0D private, 18 0E joint. Never BlueRetro connection candidates. No active controller notifications.");
    }
    @Override protected void onResume(){super.onResume();foreground=true;}
    @Override protected void onPause(){foreground=false;super.onPause();}
    @Override protected void onStop(){if(active)cleanup("Activity no longer visible");super.onStop();}
    @Override protected void onDestroy(){if(active)cleanup("Activity destroyed");super.onDestroy();}
    @Override public void onRequestPermissionsResult(int r,String[] p,int[] g){super.onRequestPermissionsResult(r,p,g);if(r==18)append("Nearby permissions granted="+permitted());}
    private boolean noLinks(){
        int[] states={BluetoothProfile.STATE_CONNECTED,BluetoothProfile.STATE_CONNECTING};
        int clients=manager.getDevicesMatchingConnectionStates(BluetoothProfile.GATT,states).size();
        int servers=manager.getDevicesMatchingConnectionStates(BluetoothProfile.GATT_SERVER,states).size();
        append("GATT active/pending client="+clients+" server="+servers);
        return clients==0 && servers==0;
    }
    private void begin(int requestedMode){
        if(active||!foreground)return;
        if(!isolated.isChecked()||!permitted()){append("Confirm isolation and grant permissions first.");return;}
        if(requestedMode!=Profile.SCAN&&!pairGate.isChecked()){append("Explicit test pairing consent required.");return;}
        try{
            BluetoothAdapter a=manager==null?null:manager.getAdapter();
            if(a==null||!a.isEnabled()){append("Bluetooth unavailable/OFF");return;}
            if(!noLinks()){append("STOP: existing GATT links");return;}
            advertiser=a.getBluetoothLeAdvertiser();
            if(advertiser==null){append("FAIL: advertiser unavailable");return;}
            active=true;mode=requestedMode;session.reset();start.setEnabled(false);transport.setEnabled(false);joint.setEnabled(false);final int t=++generation;
            append("Diagnostic mode "+Integer.toHexString(mode));
            if(mode==Profile.SCAN){advertise(t);return;}
            server=manager.openGattServer(this,new BluetoothGattServerCallback(){
                @Override public void onServiceAdded(int status,BluetoothGattService svc){ui.post(()->registered(t,status,svc));}
                @Override public void onConnectionStateChange(BluetoothDevice d,int status,int state){ui.post(()->connection(t,d,status,state));}
                @Override public void onMtuChanged(BluetoothDevice d,int m){ui.post(()->{if(active&&generation==t&&d.equals(peer)&&m>=23&&m<=517)mtu=m;});}
                @Override public void onCharacteristicReadRequest(BluetoothDevice d,int id,int off,BluetoothGattCharacteristic c){ui.post(()->read(t,d,id,off,c.getService().getUuid(),c.getUuid(),null));}
                @Override public void onCharacteristicWriteRequest(BluetoothDevice d,int id,BluetoothGattCharacteristic c,boolean prep,boolean response,int off,byte[] data){byte[] value=data==null?null:data.clone();ui.post(()->write(t,d,id,off,c.getService().getUuid(),c.getUuid(),null,prep,response,value));}
                @Override public void onDescriptorReadRequest(BluetoothDevice d,int id,int off,BluetoothGattDescriptor c){ui.post(()->read(t,d,id,off,c.getCharacteristic().getService().getUuid(),c.getCharacteristic().getUuid(),c.getUuid()));}
                @Override public void onDescriptorWriteRequest(BluetoothDevice d,int id,BluetoothGattDescriptor c,boolean prep,boolean response,int off,byte[] data){byte[] value=data==null?null:data.clone();ui.post(()->write(t,d,id,off,c.getCharacteristic().getService().getUuid(),c.getCharacteristic().getUuid(),c.getUuid(),prep,response,value));}
                @Override public void onExecuteWrite(BluetoothDevice d,int id,boolean execute){ui.post(()->{if(active&&generation==t)reply(d,id,ATT_UNSUPPORTED,0,null);});}
            });
            if(server==null){cleanup("FAIL: openGattServer");return;}
            submit(t,1,privateService());
        }catch(RuntimeException e){cleanup("FAIL: "+e.getClass().getSimpleName());}
    }
    private void submit(int t,int step,BluetoothGattService s){
        if(!noLinks()){cleanup("STOP: GATT link appeared");return;}
        phase=step;
        boolean accepted=server.addService(s);
        append((step==1?"PRIVATE":"HIDS")+" addService returned "+accepted);
        if(!accepted){cleanup("FAIL: registration rejected");return;}
        ui.postDelayed(()->{if(active&&generation==t&&phase==step)cleanup("TIMEOUT: registration callback");},REGISTER_MS);
    }
    private void registered(int t,int status,BluetoothGattService s){
        if(!active||generation!=t)return;
        try{
            UUID expected=phase==1?PRIVATE:phase==2?HID:null;
            boolean match=expected!=null&&s!=null&&expected.equals(s.getUuid());
            boolean present=match&&server.getService(expected)!=null;
            append("onServiceAdded status="+status+" UUID match="+match+" lookup="+present);
            if(status!=BluetoothGatt.GATT_SUCCESS||!present){cleanup("FAIL: callback mismatch or rejection");return;}
            if(phase==1&&mode==Profile.JOINT){submit(t,2,hidService());return;}
            if(server.getService(PRIVATE)==null||mode==Profile.JOINT&&server.getService(HID)==null){cleanup("FAIL: required service lookup");return;}
            append(mode==Profile.JOINT?"JOINT GATT REGISTRATION PASS":"PRIVATE GATT REGISTRATION PASS");
            advertise(t);
        }catch(RuntimeException e){cleanup("FAIL: "+e.getClass().getSimpleName());}
    }
    private void advertise(int t){
        if(!noLinks()){cleanup("STOP: GATT link appeared");return;}
        phase=3;final BluetoothLeAdvertiser owner=advertiser;
        final boolean connectable=mode!=Profile.SCAN;
        final int timeout=connectable?CONNECT_MS:SCAN_MS;
        advCallback=new AdvertiseCallback(){
            @Override public void onStartSuccess(AdvertiseSettings s){ui.post(()->{
                if(!active||generation!=t){try{owner.stopAdvertising(this);}catch(RuntimeException ignored){}return;}
                try{
                    if(phase!=3||s==null||s.isConnectable()!=connectable
                       ||connectable&&(server==null||server.getService(PRIVATE)==null
                       ||mode==Profile.JOINT&&server.getService(HID)==null)){cleanup("FAIL: advertising verification");return;}
                    phase=4;append("LOCAL ADVERTISING PASS connectable="+connectable+"; wait for independent PC");
                }catch(RuntimeException e){cleanup("FAIL: "+e.getClass().getSimpleName());}
            });}
            @Override public void onStartFailure(int code){ui.post(()->{if(active&&generation==t)cleanup("FAIL: advertising callback code="+code);});}
        };
        AdvertiseSettings.Builder settings=new AdvertiseSettings.Builder().setAdvertiseMode(AdvertiseSettings.ADVERTISE_MODE_LOW_POWER).setTxPowerLevel(AdvertiseSettings.ADVERTISE_TX_POWER_LOW).setConnectable(connectable).setTimeout(timeout);
        if(Build.VERSION.SDK_INT>=34)settings.setDiscoverable(false);
        AdvertiseData.Builder data=new AdvertiseData.Builder().setIncludeDeviceName(false).setIncludeTxPowerLevel(false).addServiceData(new ParcelUuid(PRIVATE),Profile.marker(mode));
        if(mode==Profile.JOINT)data.addServiceUuid(new ParcelUuid(HID));
        AdvertiseData packet=data.build();
        advertiser.startAdvertising(settings.build(),packet,advCallback);
        ui.postDelayed(()->{if(active&&generation==t)cleanup("Bounded test window finished");},timeout);
    }
    private void connection(int t,BluetoothDevice d,int status,int state){
        if(!active||generation!=t)return;
        try{
            if(state==BluetoothProfile.STATE_CONNECTED){
                if(status!=BluetoothGatt.GATT_SUCCESS||phase<3||peer!=null&&!peer.equals(d)){server.cancelConnection(d);cleanup("STOP: unexpected or failed peer");return;}
                if(peer==null){peer=d;approved=false;approve.setEnabled(true);if(advertiser!=null&&advCallback!=null)advertiser.stopAdvertising(advCallback);
                    append("REMOTE CONNECTION: "+d.getAddress()+" — approve only if this is your PC");
                }
            }else if(state==BluetoothProfile.STATE_DISCONNECTED&&d.equals(peer))cleanup("Peer disconnected");
        }catch(RuntimeException e){cleanup("Connection exception: "+e.getClass().getSimpleName());}
    }
    private boolean authorised(BluetoothDevice d){return approved&&pairGate.isChecked()&&isolated.isChecked()&&d.equals(peer)&&d.getBondState()==BluetoothDevice.BOND_BONDED;}
    private void reply(BluetoothDevice d,int id,int status,int offset,byte[] v){
        try{boolean ok=server.sendResponse(d,id,status,offset,v);append("ATT response status="+status+" queued="+ok+(v==null?"":" bytes="+v.length));if(!ok)cleanup("Response rejected");}
        catch(RuntimeException e){cleanup("Response exception: "+e.getClass().getSimpleName());}
    }
    private void read(int t,BluetoothDevice d,int id,int off,UUID svc,UUID ch,UUID desc){
        if(!active||generation!=t)return;
        try{
            if(!authorised(d)){reply(d,id,ATT_AUTH,off,null);return;}
            byte[] v=null;
            if(svc.equals(PRIVATE)&&desc==null){
                if(ch.equals(PRIVATE_VALUE))v=Profile.marker(mode);
                else if(ch.equals(RESPONSE)){v=session.response();if(v==null){reply(d,id,ATT_NOT_READY,off,null);return;}}
            }
            if(svc.equals(HID)){
                if(desc==null){
                    if(ch.equals(std(0x2a4a)))v=Profile.info();
                    else if(ch.equals(std(0x2a4b)))v=Profile.map();
                    else if(ch.equals(std(0x2a4d)))v=Profile.neutral();
                }else if(ch.equals(std(0x2a4d))){
                    if(desc.equals(std(0x2908)))v=Profile.reference();
                    else if(desc.equals(std(0x2902)))v=new byte[]{(byte)ccc,0};
                }
            }
            if(v==null){reply(d,id,ATT_UNSUPPORTED,off,null);return;}
            byte[] slice=Profile.slice(v,off,mtu);
            append("READ "+ch+(desc==null?"":" descriptor "+desc)+" offset="+off+" bonded=true");
            reply(d,id,slice==null?ATT_OFFSET:BluetoothGatt.GATT_SUCCESS,off,slice);
        }catch(RuntimeException e){cleanup("Read exception: "+e.getClass().getSimpleName());}
    }
    private void write(int t,BluetoothDevice d,int id,int off,UUID svc,UUID ch,UUID desc,boolean prep,boolean response,byte[] v){
        if(!active||generation!=t)return;
        try{
            int status=ATT_UNSUPPORTED;
            if(!authorised(d))status=ATT_AUTH;
            else if(off!=0)status=ATT_OFFSET;
            else if(!prep&&response&&svc.equals(PRIVATE)&&ch.equals(CHALLENGE)&&desc==null){
                if(v==null||v.length!=Profile.FRAME_SIZE)status=ATT_INVALID_LENGTH;
                else if(!session.accept(v))status=ATT_NOT_READY;
                else{status=BluetoothGatt.GATT_SUCCESS;append("DIAGNOSTIC CHALLENGE accepted (12 B; bonded)");}
            }else if(!prep&&svc.equals(HID)){
                if(ch.equals(std(0x2a4d))&&std(0x2902).equals(desc)){
                    int next=Profile.ccc(v);if(next<0)status=ATT_INVALID_LENGTH;else{ccc=next;status=0;append("CCC="+ccc+" (no notifications in this stage)");}
                }else if(ch.equals(std(0x2a4c))&&desc==null){
                    int next=Profile.control(v);if(next<0)status=ATT_INVALID_LENGTH;else{control=next;status=0;append("HID control="+control);}
                }
            }
            if(response)reply(d,id,status,off,null);
        }catch(RuntimeException e){cleanup("Write exception: "+e.getClass().getSimpleName());}
    }
    private void cleanup(String reason){
        ++generation;active=false;phase=0;mode=0;approved=false;ccc=0;control=1;mtu=23;session.reset();approve.setEnabled(false);
        BluetoothLeAdvertiser a=advertiser;AdvertiseCallback c=advCallback;advertiser=null;advCallback=null;
        BluetoothGattServer s=server;server=null;BluetoothDevice d=peer;peer=null;append(reason);
        if(a!=null&&c!=null)try{a.stopAdvertising(c);append("Advertising stop requested");}catch(RuntimeException e){append("Stop exception: "+e.getClass().getSimpleName());}
        if(s!=null){
            if(d!=null)try{s.cancelConnection(d);}catch(RuntimeException e){append("Disconnect exception: "+e.getClass().getSimpleName());}
            try{s.clearServices();append("Temporary service cleanup requested");}catch(RuntimeException e){append("Clear exception: "+e.getClass().getSimpleName());}
            try{s.close();append("GATT server closed");}catch(RuntimeException e){append("Close exception: "+e.getClass().getSimpleName());}
        }
        start.setEnabled(true);transport.setEnabled(true);joint.setEnabled(true);pairGate.setChecked(false);
    }
    private static BluetoothGattService privateService(){
        BluetoothGattService s=new BluetoothGattService(PRIVATE,BluetoothGattService.SERVICE_TYPE_PRIMARY);
        s.addCharacteristic(new BluetoothGattCharacteristic(PRIVATE_VALUE,BluetoothGattCharacteristic.PROPERTY_READ,BluetoothGattCharacteristic.PERMISSION_READ_ENCRYPTED));
        s.addCharacteristic(new BluetoothGattCharacteristic(CHALLENGE,BluetoothGattCharacteristic.PROPERTY_WRITE,BluetoothGattCharacteristic.PERMISSION_WRITE_ENCRYPTED));
        s.addCharacteristic(new BluetoothGattCharacteristic(RESPONSE,BluetoothGattCharacteristic.PROPERTY_READ,BluetoothGattCharacteristic.PERMISSION_READ_ENCRYPTED));
        return s;
    }
    private static BluetoothGattService hidService(){
        BluetoothGattService s=new BluetoothGattService(HID,BluetoothGattService.SERVICE_TYPE_PRIMARY);
        int read=BluetoothGattCharacteristic.PROPERTY_READ, enc=BluetoothGattCharacteristic.PERMISSION_READ_ENCRYPTED, encw=BluetoothGattCharacteristic.PERMISSION_WRITE_ENCRYPTED;
        s.addCharacteristic(new BluetoothGattCharacteristic(std(0x2a4a),read,enc));
        s.addCharacteristic(new BluetoothGattCharacteristic(std(0x2a4b),read,enc));
        s.addCharacteristic(new BluetoothGattCharacteristic(std(0x2a4c),BluetoothGattCharacteristic.PROPERTY_WRITE_NO_RESPONSE,encw));
        BluetoothGattCharacteristic report=new BluetoothGattCharacteristic(std(0x2a4d),read|BluetoothGattCharacteristic.PROPERTY_NOTIFY,enc);
        report.addDescriptor(new BluetoothGattDescriptor(std(0x2902),enc|encw));
        report.addDescriptor(new BluetoothGattDescriptor(std(0x2908),enc));
        s.addCharacteristic(report);return s;
    }
}
