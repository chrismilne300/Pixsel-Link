from pathlib import Path
import xml.etree.ElementTree as ET
import re
root = Path(__file__).resolve().parents[1]
manifest = ET.parse(root/'app/src/main/AndroidManifest.xml').getroot()
a = '{http://schemas.android.com/apk/res/android}'
assert manifest.attrib['package']=='com.pixsel.link.lab18g'
assert [p.attrib[a+'name'] for p in manifest.findall('uses-permission')]==['android.permission.BLUETOOTH_CONNECT']
s = (root/'app/src/main/java/com/pixsel/link/lab18g/MainActivity.java').read_text()
for forbidden in ('startAdvertising','startAdvertisingSet','createBond','removeBond','connectGatt','notifyCharacteristicChanged','sendResponse','setName','getAddress','getRemoteDevice','getDeclaredMethod','setAccessible','startDiscovery','startScan'):
    assert not re.search(r'\b'+forbidden+r'\s*\(',s), forbidden
for required in ('openGattServer','addService','onServiceAdded','getService','clearServices','close','onPause','getDevicesMatchingConnectionStates'):
    assert required+'(' in s, required
assert 'TIMEOUT_MS = 10000' in s
assert 'generation==token' in s
assert 'if(hid && !controlPassed)' in s
print('Scope guard PASS: separate package, CONNECT only, no advertising/pairing/peer data APIs, bounded cleanup hooks.')
