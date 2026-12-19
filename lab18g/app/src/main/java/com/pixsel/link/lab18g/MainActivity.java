package com.pixsel.link.lab18g;

import android.Manifest;
import android.app.Activity;
import android.bluetooth.*;
import android.content.*;
import android.content.pm.PackageManager;
import android.os.*;
import android.view.*;
import android.widget.*;
import java.util.UUID;

public final class MainActivity extends Activity {
    private final Handler ui = new Handler(Looper.getMainLooper());
    private final StringBuilder log = new StringBuilder();
    private BluetoothManager manager;
    private BluetoothGattServer server;
    private BluetoothGattService requested;
    private int generation;
    private TextView output;
    private CheckBox isolated;
    private Button runControl, runHid, stop;
    private boolean controlPassed;
    private boolean active, foreground;
    private static final int PERMISSION_REQUEST = 18;
    private static final int TIMEOUT_MS = 10000;
    private static final UUID HIDS = standard(0x1812);
    private static final UUID CONTROL = own(0x1812);

    private static UUID standard(int id) {
        return UUID.fromString(String.format(java.util.Locale.ROOT, "%08x-0000-1000-8000-00805f9b34fb", id));
    }
    private static UUID own(int id) {
        return UUID.fromString(String.format(java.util.Locale.ROOT, "b6e1%04x-7b42-4f46-a1bc-18a700000001", id));
    }
    private static UUID attr(int id, boolean hid) { return hid ? standard(id) : own(id); }
    private void append(String s) {
        log.append(SystemClock.elapsedRealtime()).append(" ms: ").append(s).append('\n');
        output.setText(log.toString());
    }
    private boolean permitted() {
        return checkSelfPermission(Manifest.permission.BLUETOOTH_CONNECT) == PackageManager.PERMISSION_GRANTED;
    }
    private Button button(LinearLayout layout, String label, Runnable action) {
        Button b = new Button(this); b.setText(label); b.setAllCaps(false);
        b.setOnClickListener(v -> action.run()); layout.addView(b); return b;
    }
    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        manager = getSystemService(BluetoothManager.class);
        ScrollView scroll = new ScrollView(this);
        LinearLayout layout = new LinearLayout(this); layout.setOrientation(LinearLayout.VERTICAL);
        int pad = (int)(16*getResources().getDisplayMetrics().density);
        layout.setPadding(pad,pad,pad,pad); scroll.addView(layout); setContentView(scroll);
        TextView title = new TextView(this); title.setTextSize(24); title.setText("Pixsel Link • Lab18G"); layout.addView(title);
        TextView instructions = new TextView(this);
        instructions.setText("BLE GATT registration only. Turn off the Nomad/BlueRetro and other Bluetooth accessories nearby; keep phone Bluetooth ON. No advertising, pairing, messages or controller reports. Temporary services are removed automatically. Existing GATT links may receive a service-change notice, so isolate first.");
        layout.addView(instructions);
        isolated = new CheckBox(this); isolated.setText("Other Bluetooth accessories are disconnected/off"); layout.addView(isolated);
        button(layout,"Grant Nearby devices permission",() -> {
            if (!permitted()) requestPermissions(new String[]{Manifest.permission.BLUETOOTH_CONNECT}, PERMISSION_REQUEST);
            else append("Nearby permission already granted");
        });
        runControl = button(layout,"1. Test private control service",() -> start(false));
        runHid = button(layout,"2. Test HID service (1812)",() -> start(true));
        stop = button(layout,"Stop / remove temporary service",() -> cleanup("Stopped by user"));
        button(layout,"Copy diagnostic log",() -> {
            ClipboardManager clipboard = getSystemService(ClipboardManager.class);
            clipboard.setPrimaryClip(ClipData.newPlainText("Lab18G",log.toString()));
            Toast.makeText(this,"Log copied",Toast.LENGTH_SHORT).show();
        });
        output = new TextView(this); output.setTextSize(13); output.setTypeface(android.graphics.Typeface.MONOSPACE); output.setTextIsSelectable(true); layout.addView(output);
        append("Android API " + Build.VERSION.SDK_INT + "; model " + Build.MODEL);
        append("Registration-only diagnostic, not an operational HOGP controller.");
    }
    @Override protected void onResume() { super.onResume(); foreground=true; }
    @Override protected void onPause() { foreground=false; if(active) cleanup("Left foreground"); super.onPause(); }
    @Override protected void onDestroy() { if(active) cleanup("Activity destroyed"); super.onDestroy(); }
    @Override public void onRequestPermissionsResult(int r, String[] p, int[] g) {
        super.onRequestPermissionsResult(r,p,g);
        if(r==PERMISSION_REQUEST) append("Nearby permission granted=" + permitted());
    }
    private boolean noGattConnections() {
        int[] states = {BluetoothProfile.STATE_CONNECTED, BluetoothProfile.STATE_CONNECTING};
        int clients = manager.getDevicesMatchingConnectionStates(BluetoothProfile.GATT,states).size();
        int servers = manager.getDevicesMatchingConnectionStates(BluetoothProfile.GATT_SERVER,states).size();
        append("GATT active/pending counts: client="+clients+" server="+servers);
        return clients==0 && servers==0;
    }
    private void start(boolean hid) {
        if(active || !foreground) return;
        if(!isolated.isChecked()) { append("Confirm isolation first."); return; }
        if(!permitted()) { append("Grant Nearby devices permission first."); return; }
        if(hid && !controlPassed) { append("Run the private control service successfully first."); return; }
        if(!hid) controlPassed=false;
        try {
            BluetoothAdapter adapter = manager == null ? null : manager.getAdapter();
            if(adapter == null || !adapter.isEnabled()) { append("Bluetooth unavailable or OFF; enable manually."); return; }
            append("LE feature="+getPackageManager().hasSystemFeature(PackageManager.FEATURE_BLUETOOTH_LE));
            if(!noGattConnections()) { append("STOP: existing GATT connection; disconnect accessories first."); return; }
            active=true; final int token=++generation;
            runControl.setEnabled(false); runHid.setEnabled(false);
            requested=makeService(hid);
            server=manager.openGattServer(this,new BluetoothGattServerCallback(){
                @Override public void onServiceAdded(int status,BluetoothGattService service) {
                    ui.post(() -> complete(token,hid,status,service));
                }
                @Override public void onConnectionStateChange(BluetoothDevice d,int status,int state) {
                    if(state==BluetoothProfile.STATE_CONNECTED) ui.post(() -> unexpected(token));
                }
                @Override public void onCharacteristicReadRequest(BluetoothDevice d,int id,int off,BluetoothGattCharacteristic c) {
                    ui.post(() -> unexpected(token));
                }
                @Override public void onCharacteristicWriteRequest(BluetoothDevice d,int id,BluetoothGattCharacteristic c,boolean prep,boolean response,int off,byte[] data) {
                    ui.post(() -> unexpected(token));
                }
                @Override public void onDescriptorReadRequest(BluetoothDevice d,int id,int off,BluetoothGattDescriptor desc) {
                    ui.post(() -> unexpected(token));
                }
                @Override public void onDescriptorWriteRequest(BluetoothDevice d,int id,BluetoothGattDescriptor desc,boolean prep,boolean response,int off,byte[] data) {
                    ui.post(() -> unexpected(token));
                }
            });
            append("openGattServer returned "+(server!=null));
            if(server==null) {cleanup("FAIL: openGattServer null");return;}
            if(!noGattConnections()){cleanup("STOP: GATT connection appeared");return;}
            boolean accepted=server.addService(requested);
            append((hid?"HIDS":"CONTROL")+" addService returned "+accepted);
            if(!accepted) {cleanup("FAIL: addService rejected synchronously");return;}
            ui.postDelayed(() -> {if(active && generation==token) cleanup("TIMEOUT: no callback; outcome unknown");},TIMEOUT_MS);
        } catch(RuntimeException e) {cleanup("FAIL: "+e.getClass().getSimpleName());}
    }
    private void unexpected(int token) {
        if(active && generation==token) cleanup("STOP: unexpected peer activity; no attribute data sent");
    }
    private void complete(int token,boolean hid,int status,BluetoothGattService actual) {
        if(!active || generation!=token) return;
        boolean match=actual!=null && requested.getUuid().equals(actual.getUuid());
        append("onServiceAdded status="+status+" UUID match="+match);
        boolean present=false;
        try { present=match && server.getService(requested.getUuid())!=null; }
        catch(RuntimeException e) {append("Local lookup failed: "+e.getClass().getSimpleName());}
        append("Local server lookup present="+present);
        boolean pass=status==BluetoothGatt.GATT_SUCCESS && match && present;
        if(pass && !hid) controlPassed=true;
        if(hid) append(pass?"HIDS REGISTRATION PASS (not pairing/connection)":"HIDS REGISTRATION FAIL/INCONCLUSIVE");
        else append(pass?"CONTROL REGISTRATION PASS":"CONTROL REGISTRATION FAIL/INCONCLUSIVE");
        cleanup("Registration test finished");
    }
    private void cleanup(String reason) {
        ++generation; active=false;
        BluetoothGattServer s=server; server=null; requested=null;
        append(reason);
        if(s!=null) {
            try {s.clearServices(); append("clearServices requested (this server only)");}
            catch(RuntimeException e){append("clearServices exception: "+e.getClass().getSimpleName());}
            try {s.close(); append("GATT server closed");}
            catch(RuntimeException e){append("close exception: "+e.getClass().getSimpleName());}
        }
        runControl.setEnabled(true); runHid.setEnabled(true);
    }
    private static BluetoothGattService makeService(boolean hid) {
        BluetoothGattService s=new BluetoothGattService(hid?HIDS:CONTROL,BluetoothGattService.SERVICE_TYPE_PRIMARY);
        int read=BluetoothGattCharacteristic.PROPERTY_READ, write=BluetoothGattCharacteristic.PROPERTY_WRITE_NO_RESPONSE;
        int encRead=BluetoothGattCharacteristic.PERMISSION_READ_ENCRYPTED, encWrite=BluetoothGattCharacteristic.PERMISSION_WRITE_ENCRYPTED;
        s.addCharacteristic(new BluetoothGattCharacteristic(attr(0x2a4a,hid),read,encRead));
        s.addCharacteristic(new BluetoothGattCharacteristic(attr(0x2a4b,hid),read,encRead));
        s.addCharacteristic(new BluetoothGattCharacteristic(attr(0x2a4c,hid),write,encWrite));
        BluetoothGattCharacteristic report=new BluetoothGattCharacteristic(attr(0x2a4d,hid),read|BluetoothGattCharacteristic.PROPERTY_NOTIFY,encRead);
        report.addDescriptor(new BluetoothGattDescriptor(standard(0x2902),BluetoothGattDescriptor.PERMISSION_READ_ENCRYPTED|BluetoothGattDescriptor.PERMISSION_WRITE_ENCRYPTED));
        report.addDescriptor(new BluetoothGattDescriptor(attr(0x2908,hid),BluetoothGattDescriptor.PERMISSION_READ_ENCRYPTED));
        s.addCharacteristic(report);
        return s;
    }
}
