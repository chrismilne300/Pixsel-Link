package com.pixsel.link.lab18l;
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
    private static final int REGISTER_MS=10000, AD_MS=10000;
    private final Handler ui=new Handler(Looper.getMainLooper());
    private final StringBuilder log=new StringBuilder();
    private BluetoothManager manager;
    private BluetoothGattServer server;
    private BluetoothLeAdvertiser advertiser;
    private AdvertiseCallback advCallback;
    private TextView output;
    private CheckBox isolated;
    private Button start;
    private int generation, phase;
    private boolean active, foreground;
    private void append(String s){log.append(SystemClock.elapsedRealtime()).append(" ms: ").append(s).append('\n');output.setText(log.toString());}
    private Button button(LinearLayout l,String label,Runnable r){Button b=new Button(this);b.setText(label);b.setAllCaps(false);b.setOnClickListener(v->r.run());l.addView(b);return b;}
    private boolean permitted(){return checkSelfPermission(Manifest.permission.BLUETOOTH_CONNECT)==PackageManager.PERMISSION_GRANTED && checkSelfPermission(Manifest.permission.BLUETOOTH_ADVERTISE)==PackageManager.PERMISSION_GRANTED;}
    @Override public void onCreate(Bundle state){
        super.onCreate(state);
        manager=getSystemService(BluetoothManager.class);
        ScrollView scroll=new ScrollView(this);
        LinearLayout l=new LinearLayout(this);l.setOrientation(LinearLayout.VERTICAL);
        int pad=(int)(16*getResources().getDisplayMetrics().density);l.setPadding(pad,pad,pad,pad);scroll.addView(l);setContentView(scroll);
        TextView title=new TextView(this);title.setTextSize(24);title.setText("Pixsel Link • Lab18L");l.addView(title);
        TextView info=new TextView(this);info.setText("Joint service registration + connectable advertising test only. Turn OFF Nomad/BlueRetro and other Bluetooth accessories. Keep Bluetooth ON. Temporary 10-second advertising window. Do not approve any pairing prompt. Unexpected peer activity ends test. No controller reports, no service values served.");l.addView(info);
        isolated=new CheckBox(this);isolated.setText("Other Bluetooth accessories off/disconnected");l.addView(isolated);
        button(l,"Grant Nearby devices permission",()->{if(!permitted()) requestPermissions(new String[]{Manifest.permission.BLUETOOTH_CONNECT,Manifest.permission.BLUETOOTH_ADVERTISE},18);else append("Permissions already granted");});
        start=button(l,"Run joint registration + advertising test",this::begin);
        button(l,"Stop and clean up",()->cleanup("Stopped by user"));
        button(l,"Copy diagnostic log",()->getSystemService(ClipboardManager.class).setPrimaryClip(ClipData.newPlainText("Lab18L",log.toString())));
        output=new TextView(this);output.setTextSize(13);output.setTypeface(android.graphics.Typeface.MONOSPACE);output.setTextIsSelectable(true);l.addView(output);
        append("Android API "+Build.VERSION.SDK_INT+"; model "+Build.MODEL);
        append("Diagnostic marker 18 0A; not operational HOGP or BlueRetro pairing.");
    }
    @Override protected void onResume(){super.onResume();foreground=true;}
    @Override protected void onPause(){foreground=false;if(active)cleanup("Left foreground");super.onPause();}
    @Override protected void onDestroy(){if(active)cleanup("Activity destroyed");super.onDestroy();}
    @Override public void onRequestPermissionsResult(int r,String[] p,int[] g){super.onRequestPermissionsResult(r,p,g);if(r==18)append("Nearby permissions granted="+permitted());}
    private boolean noLinks(){
        int[] states={BluetoothProfile.STATE_CONNECTED,BluetoothProfile.STATE_CONNECTING};
        int clients=manager.getDevicesMatchingConnectionStates(BluetoothProfile.GATT,states).size();
        int servers=manager.getDevicesMatchingConnectionStates(BluetoothProfile.GATT_SERVER,states).size();
        append("GATT active/pending client="+clients+" server="+servers);
        return clients==0 && servers==0;
    }
    private void begin(){
        if(active||!foreground)return;
        if(!isolated.isChecked()||!permitted()){append("Confirm isolation and grant permissions first.");return;}
        try{
            BluetoothAdapter a=manager==null?null:manager.getAdapter();
            if(a==null||!a.isEnabled()){append("Bluetooth unavailable/OFF");return;}
            if(!noLinks()){append("STOP: existing GATT links");return;}
            advertiser=a.getBluetoothLeAdvertiser();
            if(advertiser==null){append("FAIL: advertiser unavailable");return;}
            active=true;start.setEnabled(false);final int t=++generation;
            server=manager.openGattServer(this,new BluetoothGattServerCallback(){
                @Override public void onServiceAdded(int status,BluetoothGattService svc){ui.post(()->registered(t,status,svc));}
                @Override public void onConnectionStateChange(BluetoothDevice d,int status,int state){if(state==BluetoothProfile.STATE_CONNECTED||state==BluetoothProfile.STATE_CONNECTING) ui.post(()->unexpected(t,d));}
                @Override public void onCharacteristicReadRequest(BluetoothDevice d,int id,int off,BluetoothGattCharacteristic c){ui.post(()->unexpected(t,d));}
                @Override public void onCharacteristicWriteRequest(BluetoothDevice d,int id,BluetoothGattCharacteristic c,boolean prep,boolean response,int off,byte[] data){ui.post(()->unexpected(t,d));}
                @Override public void onDescriptorReadRequest(BluetoothDevice d,int id,int off,BluetoothGattDescriptor c){ui.post(()->unexpected(t,d));}
                @Override public void onDescriptorWriteRequest(BluetoothDevice d,int id,BluetoothGattDescriptor c,boolean prep,boolean response,int off,byte[] data){ui.post(()->unexpected(t,d));}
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
            if(phase==1){submit(t,2,hidService());return;}
            if(server.getService(PRIVATE)==null||server.getService(HID)==null){cleanup("FAIL: joint service lookup");return;}
            append("JOINT GATT REGISTRATION PASS");
            advertise(t);
        }catch(RuntimeException e){cleanup("FAIL: "+e.getClass().getSimpleName());}
    }
    private void advertise(int t){
        if(!noLinks()){cleanup("STOP: GATT link appeared");return;}
        phase=3;final BluetoothLeAdvertiser owner=advertiser;
        advCallback=new AdvertiseCallback(){
            @Override public void onStartSuccess(AdvertiseSettings s){ui.post(()->{
                if(!active||generation!=t){try{owner.stopAdvertising(this);}catch(RuntimeException ignored){}return;}
                try{
                    if(phase!=3||s==null||!s.isConnectable()||server.getService(PRIVATE)==null||server.getService(HID)==null){cleanup("FAIL: joint advertising verification");return;}
                    phase=4;append("JOINT LOCAL ADVERTISING PASS (connectable; no remote result inferred)");
                }catch(RuntimeException e){cleanup("FAIL: "+e.getClass().getSimpleName());}
            });}
            @Override public void onStartFailure(int code){ui.post(()->{if(active&&generation==t)cleanup("FAIL: advertising callback code="+code);});}
        };
        AdvertiseSettings.Builder settings=new AdvertiseSettings.Builder().setAdvertiseMode(AdvertiseSettings.ADVERTISE_MODE_LOW_POWER).setTxPowerLevel(AdvertiseSettings.ADVERTISE_TX_POWER_LOW).setConnectable(true).setTimeout(AD_MS);
        if(Build.VERSION.SDK_INT>=34)settings.setDiscoverable(false);
        AdvertiseData packet=new AdvertiseData.Builder().setIncludeDeviceName(false).setIncludeTxPowerLevel(false).addServiceUuid(new ParcelUuid(HID)).addServiceData(new ParcelUuid(PRIVATE),new byte[]{0x18,0x0a}).build();
        advertiser.startAdvertising(settings.build(),packet,advCallback);
        ui.postDelayed(()->{if(active&&generation==t)cleanup(phase==4?"Advertising window finished":"TIMEOUT: no successful advertising callback");},AD_MS);
    }
    private void unexpected(int t,BluetoothDevice d){
        if(!active||generation!=t)return;
        if(server!=null&&d!=null){try{server.cancelConnection(d);}catch(RuntimeException e){append("Own connection cancellation exception: "+e.getClass().getSimpleName());}}
        cleanup("STOP: unexpected peer activity; no attribute data sent or pairing requested");
    }
    private void cleanup(String reason){
        ++generation;active=false;phase=0;
        BluetoothLeAdvertiser a=advertiser;AdvertiseCallback c=advCallback;advertiser=null;advCallback=null;
        BluetoothGattServer s=server;server=null;append(reason);
        if(a!=null&&c!=null)try{a.stopAdvertising(c);append("Advertising stop requested");}catch(RuntimeException e){append("Stop exception: "+e.getClass().getSimpleName());}
        if(s!=null){
            try{s.clearServices();append("Temporary service cleanup requested");}catch(RuntimeException e){append("Clear exception: "+e.getClass().getSimpleName());}
            try{s.close();append("GATT server closed");}catch(RuntimeException e){append("Close exception: "+e.getClass().getSimpleName());}
        }
        start.setEnabled(true);
    }
    private static BluetoothGattService privateService(){
        BluetoothGattService s=new BluetoothGattService(PRIVATE,BluetoothGattService.SERVICE_TYPE_PRIMARY);
        s.addCharacteristic(new BluetoothGattCharacteristic(UUID.fromString("b6e11819-7b42-4f46-a1bc-18a800000001"),BluetoothGattCharacteristic.PROPERTY_READ,BluetoothGattCharacteristic.PERMISSION_READ_ENCRYPTED));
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
