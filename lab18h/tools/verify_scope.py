from pathlib import Path
import re
import xml.etree.ElementTree as ET
root=Path(__file__).resolve().parents[1]
m=ET.parse(root/'app/src/main/AndroidManifest.xml').getroot()
a='{http://schemas.android.com/apk/res/android}'
assert m.attrib['package']=='com.pixsel.link.lab18h'
assert {x.attrib[a+'name'] for x in m.findall('uses-permission')}=={'android.permission.BLUETOOTH_CONNECT','android.permission.BLUETOOTH_ADVERTISE'}
s=(root/'app/src/main/java/com/pixsel/link/lab18h/MainActivity.java').read_text()
for forbidden in ('addManufacturerData','addServiceUuid','openGattServer','addService','createBond','removeBond','connectGatt','notifyCharacteristicChanged','sendResponse','setName','getAddress','getRemoteDevice','getDeclaredMethod','setAccessible','startDiscovery','startScan','startAdvertisingSet'):
    assert not re.search(r'\b'+forbidden+r'\s*\(',s), forbidden
for required in ('setConnectable(false)','setTimeout(DURATION_MS)','DURATION_MS = 15000','setDiscoverable(false)','setIncludeDeviceName(false)','setIncludeTxPowerLevel(false)','startAdvertising(','stopAdvertising(','onPause()','onStartSuccess(','onStartFailure(','generation==token','generation!=token','addServiceData(new ParcelUuid(MARKER),new byte[]{0x18,0x08})'):
    assert required in s, required
assert s.count('advertiser.startAdvertising(')==1
print('Scope guard PASS: private marker only, bounded nonconnectable advertisement, no GATT/bonds/HID identity.')
