from pathlib import Path
import re,xml.etree.ElementTree as E
root=Path(__file__).resolve().parents[1];m=E.parse(root/'app/src/main/AndroidManifest.xml').getroot();a='{http://schemas.android.com/apk/res/android}'
assert m.attrib['package']=='com.pixsel.link.lab18l'
assert {p.attrib[a+'name'] for p in m.findall('uses-permission')}=={'android.permission.BLUETOOTH_CONNECT','android.permission.BLUETOOTH_ADVERTISE'}
s=(root/'app/src/main/java/com/pixsel/link/lab18l/MainActivity.java').read_text()
for f in ('addManufacturerData','createBond','removeBond','connectGatt','sendResponse','notifyCharacteristicChanged','setName','getAddress','getRemoteDevice','getDeclaredMethod','setAccessible','startScan','startAdvertisingSet'):
    assert not re.search(r'\b'+f+r'\s*\(',s),f
for x in ('setConnectable(true)','setTimeout(AD_MS)','AD_MS=10000','REGISTER_MS=10000','new byte[]{0x18,0x0a}','submit(t,1,privateService())','submit(t,2,hidService())','server.getService(PRIVATE)','server.getService(HID)','server.cancelConnection(d)','stopAdvertising(c)','clearServices()','s.close()','onPause()','generation!=t'):
    assert x in s,x
print('Scope guard PASS: sequential joint service registration, dedicated diagnostic marker, bounded connectable advertising, no pair/report/data paths')
