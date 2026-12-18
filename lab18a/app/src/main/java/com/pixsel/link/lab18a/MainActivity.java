package com.pixsel.link.lab18a;

import android.Manifest;
import android.app.*;
import android.bluetooth.*;
import android.content.*;
import android.content.pm.PackageManager;
import android.os.*;
import android.view.*;
import android.widget.*;
import android.text.InputType;
import java.text.SimpleDateFormat;
import java.util.*;

public final class MainActivity extends Activity {
    // Identical to Lab17 Protocol.DESCRIPTOR; no photo framing or transmission here.
    static final byte[] DESCRIPTOR={5,1,9,5,(byte)0xa1,1,(byte)0x85,1,9,0x30,9,0x31,0x15,0,0x26,(byte)0xff,3,0x75,0x10,(byte)0x95,2,(byte)0x81,2,(byte)0xc0};
    static final byte[] NEUTRAL={0,2,0,2};
    static final int PERMISSIONS=11, ENABLE=12, DISCOVERABLE=13;
    private BluetoothAdapter adapter;
    private BluetoothHidDevice hid;
    private BluetoothDevice target, connected;
    private boolean registered, opening, registering, closed, receiverActive;
    private boolean reportMode=true;
    private TextView status, logView;
    private EditText address;
    private ScrollView logScroll;
    private final StringBuilder log=new StringBuilder();
    private final Handler handler=new Handler(Looper.getMainLooper());
    private final long start=SystemClock.elapsedRealtime();
    private final SimpleDateFormat utc=new SimpleDateFormat("yyyy-MM-dd'T'HH:mm:ss.SSS'Z'",Locale.US);
    private final String[] permissions={Manifest.permission.BLUETOOTH_CONNECT,Manifest.permission.BLUETOOTH_ADVERTISE,Manifest.permission.BLUETOOTH_SCAN};

    @Override public void onCreate(Bundle b){
        super.onCreate(b);
        utc.setTimeZone(TimeZone.getTimeZone("UTC"));
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        LinearLayout root=new LinearLayout(this);root.setOrientation(LinearLayout.VERTICAL);root.setPadding(dp(16),dp(12),dp(16),dp(10));
        ScrollView controlsScroll=new ScrollView(this); LinearLayout controls=new LinearLayout(this);controls.setOrientation(LinearLayout.VERTICAL);controlsScroll.addView(controls);
        TextView title=new TextView(this);title.setText("Pixsel Link  •  Lab18A");title.setTextSize(24);controls.addView(title);
        status=new TextView(this);status.setText("Not registered");status.setTextSize(17);controls.addView(status);
        TextView instructions=new TextView(this);instructions.setText("Enter your own BlueRetro Bluetooth address or select an existing bond. Keep this screen open. No photos or firmware changes.");controls.addView(instructions);
        address=new EditText(this);address.setSingleLine(true);address.setHint("BlueRetro MAC (AA:BB:CC:DD:EE:FF)");address.setInputType(InputType.TYPE_CLASS_TEXT|InputType.TYPE_TEXT_FLAG_CAP_CHARACTERS);controls.addView(address);
        button(controls,"1. Register Lab17 HID",()->setup());
        button(controls,"Select bonded device",()->chooseBond());
        button(controls,"2. Make phone discoverable (120s)",()->discoverable());
        button(controls,"Alternative: connect to selected host",()->connect());
        button(controls,"Snapshot / mark trace",()->snapshot("manual snapshot"));
        button(controls,"Send one neutral report",()->neutral());
        button(controls,"Stop HID session",()->stop());
        button(controls,"Copy diagnostic log",()->copyLog());
        root.addView(controlsScroll,new LinearLayout.LayoutParams(-1,0,3));
        logView=new TextView(this);logView.setTextSize(12);logView.setTextIsSelectable(true);
        logView.setTypeface(android.graphics.Typeface.MONOSPACE);logScroll=new ScrollView(this);logScroll.addView(logView);
        root.addView(logScroll,new LinearLayout.LayoutParams(-1,0,2));setContentView(root);
        line("Lab18A 0.1; Android API "+Build.VERSION.SDK_INT+"; model="+Build.MODEL);
        line("Local effective CoD: unavailable through this public-API diagnostic; use HCI snoop. No class override.");
        line("SDP name=Pixsel Link; description=Photo data gamepad; provider=Pixsel Studios; Lab17 descriptor (24 bytes).");
        IntentFilter f=new IntentFilter();f.addAction(BluetoothAdapter.ACTION_STATE_CHANGED);f.addAction(BluetoothAdapter.ACTION_SCAN_MODE_CHANGED);
        f.addAction(BluetoothAdapter.ACTION_DISCOVERY_STARTED);f.addAction(BluetoothAdapter.ACTION_DISCOVERY_FINISHED);
        f.addAction(BluetoothDevice.ACTION_BOND_STATE_CHANGED);f.addAction(BluetoothDevice.ACTION_ACL_CONNECTED);f.addAction(BluetoothDevice.ACTION_ACL_DISCONNECTED);
        if(Build.VERSION.SDK_INT>=33)registerReceiver(events,f,Context.RECEIVER_EXPORTED);else registerReceiver(events,f);
        receiverActive=true;
    }
    private int dp(int n){return Math.round(n*getResources().getDisplayMetrics().density);}
    private void button(LinearLayout l,String title,Runnable action){Button b=new Button(this);b.setText(title);b.setAllCaps(false);b.setOnClickListener(v->{try{action.run();}catch(RuntimeException e){line("Action failed: "+e.getClass().getSimpleName());}});l.addView(b);}
    private void line(String msg){if(closed)return;String s=utc.format(new Date())+" +"+(SystemClock.elapsedRealtime()-start)+"ms "+msg+"\n";log.append(s);if(log.length()>90000)log.delete(0,log.indexOf("\n",10000)+1);logView.setText(log.toString());logScroll.post(()->logScroll.fullScroll(View.FOCUS_DOWN));}
    private void setStatus(String s){status.setText(s);line(s);}
    private boolean allowed(){if(Build.VERSION.SDK_INT<31)return true;for(String p:permissions)if(checkSelfPermission(p)!=PackageManager.PERMISSION_GRANTED)return false;return true;}
    private boolean adapterReady(){if(!allowed()){line("Nearby devices permission required; press Register first.");return false;}if(adapter==null){BluetoothManager m=getSystemService(BluetoothManager.class);adapter=m==null?null:m.getAdapter();}if(adapter==null){line("Bluetooth adapter unavailable.");return false;}if(!adapter.isEnabled()){line("Bluetooth is disabled.");return false;}return true;}
    private void setup(){
        if(!allowed()){requestPermissions(permissions,PERMISSIONS);return;}
        BluetoothManager m=getSystemService(BluetoothManager.class);adapter=m==null?null:m.getAdapter();
        if(adapter==null){setStatus("Bluetooth unavailable");return;}
        if(!adapter.isEnabled()){startActivityForResult(new Intent(BluetoothAdapter.ACTION_REQUEST_ENABLE),ENABLE);return;}
        if(!address.getText().toString().trim().isEmpty()&&!selectTarget())return;
        snapshot("before registration");
        if(registered||registering||opening){line("Already registered or pending.");return;}
        if(hid!=null){register();return;}
        opening=true;boolean requested=adapter.getProfileProxy(this,listener,BluetoothProfile.HID_DEVICE);line("getProfileProxy(HID_DEVICE)="+requested);if(!requested){opening=false;setStatus("HID profile request rejected");return;}
        handler.postDelayed(()->{if(opening)line("Profile callback still pending after 15s");},15000);
    }
    private final BluetoothProfile.ServiceListener listener=new BluetoothProfile.ServiceListener(){
        @Override public void onServiceConnected(int p,BluetoothProfile proxy){if(closed){adapter.closeProfileProxy(p,proxy);return;}opening=false;hid=(BluetoothHidDevice)proxy;line("Profile service connected: "+p);register();}
        @Override public void onServiceDisconnected(int p){opening=registering=registered=false;hid=null;connected=null;setStatus("HID profile service disconnected: "+p);}
    };
    private void register(){if(hid==null||registered||registering)return;registering=true;
        BluetoothHidDeviceAppSdpSettings s=new BluetoothHidDeviceAppSdpSettings("Pixsel Link","Photo data gamepad","Pixsel Studios",BluetoothHidDevice.SUBCLASS2_GAMEPAD,DESCRIPTOR.clone());
        boolean ok=hid.registerApp(s,null,null,getMainExecutor(),callbacks);line("registerApp return="+ok+"; waiting for onAppStatusChanged");
        if(!ok){registering=false;setStatus("Registration request rejected");}
        handler.postDelayed(()->{if(registering)line("Registration callback still pending after 15s");},15000);
    }
    private String who(BluetoothDevice d){return d==null?"none":d.equals(target)?"selected host":"other host (redacted)";}
    private final BluetoothHidDevice.Callback callbacks=new BluetoothHidDevice.Callback(){
        @Override public void onAppStatusChanged(BluetoothDevice plugged,boolean ok){registering=false;registered=ok;if(!ok)connected=null;setStatus("onAppStatusChanged registered="+ok+" plugged="+who(plugged));snapshot("after registration callback");}
        @Override public void onConnectionStateChanged(BluetoothDevice d,int st){line("onConnectionStateChanged "+who(d)+" state="+stateName(st));if(st==BluetoothProfile.STATE_CONNECTED){if(d.equals(target)){connected=d;reportMode=true;status.setText("Selected host connected");}else{line("Rejecting unselected host; no report sent.");if(hid!=null)line("disconnect return="+hid.disconnect(d));}}else if(d.equals(connected)&&st==BluetoothProfile.STATE_DISCONNECTED){connected=null;status.setText("Selected host disconnected");}}
        @Override public void onGetReport(BluetoothDevice d,byte type,byte id,int len){line("onGetReport "+who(d)+" type="+(type&255)+" id="+(id&255)+" size="+len);if(hid!=null){if(d.equals(target)&&reportMode&&type==BluetoothHidDevice.REPORT_TYPE_INPUT&&id==1)line("replyReport neutral="+hid.replyReport(d,type,id,NEUTRAL.clone()));else line("reportError="+hid.reportError(d,BluetoothHidDevice.ERROR_RSP_UNSUPPORTED_REQ));}}
        @Override public void onSetReport(BluetoothDevice d,byte type,byte id,byte[] data){line("onSetReport "+who(d)+" type="+(type&255)+" id="+(id&255)+" length="+(data==null?0:data.length));if(hid!=null)hid.reportError(d,BluetoothHidDevice.ERROR_RSP_UNSUPPORTED_REQ);}
        @Override public void onSetProtocol(BluetoothDevice d,byte protocol){line("onSetProtocol "+who(d)+" protocol="+(protocol&255));if(d.equals(target))reportMode=protocol==BluetoothHidDevice.PROTOCOL_REPORT_MODE;}
        @Override public void onInterruptData(BluetoothDevice d,byte id,byte[] data){line("onInterruptData "+who(d)+" id="+(id&255)+" length="+(data==null?0:data.length));}
        @Override public void onVirtualCableUnplug(BluetoothDevice d){line("onVirtualCableUnplug "+who(d));if(d.equals(connected))connected=null;}
    };
    private String stateName(int s){switch(s){case 0:return "DISCONNECTED";case 1:return "CONNECTING";case 2:return "CONNECTED";case 3:return "DISCONNECTING";default:return ""+s;}}
    private boolean selectTarget(){if(!adapterReady())return false;String a=address.getText().toString().trim().toUpperCase(Locale.US);if(!BluetoothAdapter.checkBluetoothAddress(a)){line("Enter the BlueRetro's actual Bluetooth MAC or choose a bonded device.");return false;}BluetoothDevice d=adapter.getRemoteDevice(a);if(connected!=null&&!d.equals(connected)){line("Stop existing session before changing host.");return false;}target=d;line("Selected target; address omitted from export; bond="+target.getBondState());return true;}
    private void chooseBond(){if(!adapterReady())return;List<BluetoothDevice> ds=new ArrayList<>(adapter.getBondedDevices());if(ds.isEmpty()){line("No bonded devices.");return;}String[] labels=new String[ds.size()];for(int i=0;i<ds.size();i++)labels[i]=ds.get(i).getName()+" • "+ds.get(i).getAddress();new AlertDialog.Builder(this).setTitle("Select your BlueRetro only").setItems(labels,(d,i)->{address.setText(ds.get(i).getAddress());selectTarget();}).setNegativeButton("Cancel",null).show();}
    private void discoverable(){if(!registered){line("Wait for registered=true before starting.");return;}if(!selectTarget())return;line("Host-initiated trial: requesting discoverability for 120s.");startActivityForResult(new Intent(BluetoothAdapter.ACTION_REQUEST_DISCOVERABLE).putExtra(BluetoothAdapter.EXTRA_DISCOVERABLE_DURATION,120),DISCOVERABLE);}
    private void connect(){if(!registered||hid==null){line("Wait for registered=true before connecting.");return;}if(!selectTarget())return;snapshot("before app-initiated connect");if(adapter.isDiscovering()){line("Local inquiry in progress. Not connecting; wait for discovery to finish.");return;}line("hid.connect return="+hid.connect(target)+"; not proof of connection");handler.postDelayed(()->snapshot("20s after connect"),20000);}
    private void snapshot(String marker){line(marker);if(!adapterReady())return;line("scanMode="+adapter.getScanMode()+" (20=none,21=connectable,23=discoverable); local inquiry="+adapter.isDiscovering()+"; registered="+registered);if(target!=null){line("Selected host bond="+target.getBondState()+" (10=none,11=bonding,12=bonded); type="+target.getType());if(hid!=null)line("HID profile state="+stateName(hid.getConnectionState(target)));}}
    private void neutral(){if(!reportMode){line("Neutral report blocked: host requested boot mode.");return;}if(!registered||hid==null||connected==null||!connected.equals(target)||hid.getConnectionState(target)!=BluetoothProfile.STATE_CONNECTED){line("Neutral report blocked: selected host not connected.");return;}line("sendReport id=1 neutral 00020002 return="+hid.sendReport(target,1,NEUTRAL.clone()));}
    private void stop(){if(hid!=null){if(connected!=null)line("disconnect return="+hid.disconnect(connected));line("unregisterApp return="+hid.unregisterApp());}connected=null;setStatus("HID stop requested (no bonds removed)");}
    private void copyLog(){android.content.ClipboardManager c=getSystemService(android.content.ClipboardManager.class);c.setPrimaryClip(ClipData.newPlainText("Lab18A",log.toString()));Toast.makeText(this,"Diagnostic log copied",Toast.LENGTH_SHORT).show();}
    private final BroadcastReceiver events=new BroadcastReceiver(){@Override public void onReceive(Context c,Intent i){String a=i.getAction();if(a==null)return;
        if(a.equals(BluetoothAdapter.ACTION_SCAN_MODE_CHANGED))line("scan mode changed "+i.getIntExtra(BluetoothAdapter.EXTRA_PREVIOUS_SCAN_MODE,-1)+" -> "+i.getIntExtra(BluetoothAdapter.EXTRA_SCAN_MODE,-1));
        else if(a.equals(BluetoothAdapter.ACTION_STATE_CHANGED))line("adapter state="+i.getIntExtra(BluetoothAdapter.EXTRA_STATE,-1));
        else if(a.equals(BluetoothAdapter.ACTION_DISCOVERY_STARTED)||a.equals(BluetoothAdapter.ACTION_DISCOVERY_FINISHED))line(a);
        else{BluetoothDevice d=i.getParcelableExtra(BluetoothDevice.EXTRA_DEVICE);if(d==null||!d.equals(target))return;if(a.equals(BluetoothDevice.ACTION_BOND_STATE_CHANGED))line("selected bond "+i.getIntExtra(BluetoothDevice.EXTRA_PREVIOUS_BOND_STATE,-1)+" -> "+i.getIntExtra(BluetoothDevice.EXTRA_BOND_STATE,-1));else line("selected "+a);}
    }};
    @Override protected void onActivityResult(int r,int result,Intent data){super.onActivityResult(r,result,data);if(r==ENABLE){line("Enable dialog result="+result);if(result==RESULT_OK)setup();}if(r==DISCOVERABLE){line("Discoverability dialog result="+result+" seconds (0=declined)");snapshot("after discoverability dialog");}}
    @Override public void onRequestPermissionsResult(int r,String[] p,int[] g){super.onRequestPermissionsResult(r,p,g);if(r==PERMISSIONS){line("Nearby permission result="+Arrays.toString(g));if(allowed())setup();}}
    @Override protected void onStart(){super.onStart();if(logView!=null)line("Activity onStart (foreground)");}
    @Override protected void onStop(){line("Activity onStop; platform may unregister HID in background");super.onStop();}
    @Override protected void onDestroy(){closed=true;handler.removeCallbacksAndMessages(null);if(receiverActive)unregisterReceiver(events);try{if(hid!=null){hid.unregisterApp();adapter.closeProfileProxy(BluetoothProfile.HID_DEVICE,hid);}}catch(RuntimeException ignored){}super.onDestroy();}
}
