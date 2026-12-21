package com.pixsel.link.lab18h;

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
    private static final int DURATION_MS = 15000;
    private static final UUID MARKER = UUID.fromString("b6e11818-7b42-4f46-a1bc-18a800000001");
    private final Handler ui = new Handler(Looper.getMainLooper());
    private final StringBuilder log = new StringBuilder();
    private BluetoothLeAdvertiser advertiser;
    private AdvertiseCallback callback;
    private TextView output;
    private CheckBox isolated;
    private Button start;
    private boolean active, foreground;
    private int generation;
    private boolean permitted() {
        return checkSelfPermission(Manifest.permission.BLUETOOTH_ADVERTISE)==PackageManager.PERMISSION_GRANTED
            && checkSelfPermission(Manifest.permission.BLUETOOTH_CONNECT)==PackageManager.PERMISSION_GRANTED;
    }
    private void append(String message) {
        log.append(SystemClock.elapsedRealtime()).append(" ms: ").append(message).append('\n');
        output.setText(log.toString());
    }
    private Button button(LinearLayout layout,String label,Runnable action) {
        Button b=new Button(this); b.setText(label); b.setAllCaps(false);
        b.setOnClickListener(v->action.run()); layout.addView(b); return b;
    }
    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        ScrollView scroll=new ScrollView(this);
        LinearLayout layout=new LinearLayout(this); layout.setOrientation(LinearLayout.VERTICAL);
        int pad=(int)(16*getResources().getDisplayMetrics().density);
        layout.setPadding(pad,pad,pad,pad); scroll.addView(layout); setContentView(scroll);
        TextView title=new TextView(this); title.setTextSize(24); title.setText("Pixsel Link • Lab18H"); layout.addView(title);
        TextView help=new TextView(this);
        help.setText("Neutral BLE advertisement only for 15 seconds. Keep Nomad/BlueRetro off. Optional independent BLE scanner: look for private service-data UUID "+MARKER+" and marker 18 08. No pairing, connection, controller identity or messages.");
        layout.addView(help);
        isolated=new CheckBox(this); isolated.setText("Nomad/BlueRetro and other accessories off or disconnected"); layout.addView(isolated);
        button(layout,"Grant Nearby devices permission",()->{
            if(!permitted()) requestPermissions(new String[]{Manifest.permission.BLUETOOTH_ADVERTISE,Manifest.permission.BLUETOOTH_CONNECT},18);
            else append("Nearby permissions already granted");
        });
        start=button(layout,"Start 15-second advertisement",this::begin);
        button(layout,"Stop advertising",()->cleanup("Stopped by user"));
        button(layout,"Copy diagnostic log",()->{
            getSystemService(ClipboardManager.class).setPrimaryClip(ClipData.newPlainText("Lab18H",log.toString()));
        });
        output=new TextView(this); output.setTextSize(13); output.setTypeface(android.graphics.Typeface.MONOSPACE); output.setTextIsSelectable(true); layout.addView(output);
        append("Android API "+Build.VERSION.SDK_INT+"; model "+Build.MODEL);
        append("No HIDS service claimed or registered; no remote visibility proof without independent scan.");
    }
    @Override protected void onResume(){super.onResume(); foreground=true;}
    @Override protected void onPause(){foreground=false; if(active) cleanup("Left foreground"); super.onPause();}
    @Override protected void onDestroy(){if(active) cleanup("Activity destroyed"); super.onDestroy();}
    @Override public void onRequestPermissionsResult(int r,String[] p,int[] g){
        super.onRequestPermissionsResult(r,p,g); if(r==18) append("Nearby permissions granted="+permitted());
    }
    private void begin() {
        if(active || !foreground) return;
        if(!isolated.isChecked()){append("Confirm isolation first.");return;}
        if(!permitted()){append("Grant Nearby devices permission first.");return;}
        try {
            BluetoothManager manager=getSystemService(BluetoothManager.class);
            BluetoothAdapter adapter=manager==null?null:manager.getAdapter();
            if(adapter==null || !adapter.isEnabled()){append("Bluetooth unavailable or OFF.");return;}
            int[] states={BluetoothProfile.STATE_CONNECTED,BluetoothProfile.STATE_CONNECTING};
            int clients=manager.getDevicesMatchingConnectionStates(BluetoothProfile.GATT,states).size();
            int servers=manager.getDevicesMatchingConnectionStates(BluetoothProfile.GATT_SERVER,states).size();
            append("GATT active/pending: client="+clients+" server="+servers);
            if(clients!=0 || servers!=0){append("STOP: existing GATT activity");return;}
            advertiser=adapter.getBluetoothLeAdvertiser();
            if(advertiser==null){append("FAIL: no BLE advertiser");return;}
            active=true; start.setEnabled(false); final int token=++generation;
            final BluetoothLeAdvertiser owner=advertiser;
            callback=new AdvertiseCallback(){
                @Override public void onStartSuccess(AdvertiseSettings settings){
                    ui.post(()->{
                        if(!active || generation!=token){
                            try{owner.stopAdvertising(this);}catch(RuntimeException ignored){}
                            return;
                        }
                        if(settings==null || settings.isConnectable()){cleanup("FAIL: unexpected settings");return;}
                        append("LOCAL ADVERTISING START PASS; independent reception still unverified");
                    });
                }
                @Override public void onStartFailure(int code){
                    ui.post(()->{if(active && generation==token) cleanup("FAIL: advertising callback code="+code);});
                }
            };
            AdvertiseSettings.Builder settings=new AdvertiseSettings.Builder()
                .setAdvertiseMode(AdvertiseSettings.ADVERTISE_MODE_LOW_POWER)
                .setTxPowerLevel(AdvertiseSettings.ADVERTISE_TX_POWER_LOW)
                .setConnectable(false).setTimeout(DURATION_MS);
            if(Build.VERSION.SDK_INT>=34) settings.setDiscoverable(false);
            AdvertiseData data=new AdvertiseData.Builder()
                .setIncludeDeviceName(false).setIncludeTxPowerLevel(false)
                .addServiceData(new ParcelUuid(MARKER),new byte[]{0x18,0x08}).build();
            advertiser.startAdvertising(settings.build(),data,callback);
            ui.postDelayed(()->{if(active && generation==token) cleanup("15-second test ended; no remote result inferred");},DURATION_MS);
        }catch(RuntimeException e){cleanup("FAIL: "+e.getClass().getSimpleName());}
    }
    private void cleanup(String reason){
        ++generation; active=false;
        BluetoothLeAdvertiser a=advertiser; AdvertiseCallback c=callback;
        advertiser=null; callback=null;
        append(reason);
        if(a!=null && c!=null){
            try{a.stopAdvertising(c);append("Stop requested (this advertisement only)");}
            catch(RuntimeException e){append("Stop exception: "+e.getClass().getSimpleName());}
        }
        start.setEnabled(true);
    }
}
