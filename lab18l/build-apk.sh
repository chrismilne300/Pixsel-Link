#!/usr/bin/env bash
# Optional offline build without Gradle. Requires real Android SDK platform and build-tools.
set -euo pipefail
cd "$(dirname "$0")"
SDK="${ANDROID_SDK_ROOT:-${ANDROID_HOME:-}}"
if [[ -z "$SDK" ]]; then echo 'Set ANDROID_SDK_ROOT to an installed Android SDK.' >&2; exit 2; fi
PLATFORM="$SDK/platforms/android-35/android.jar"
TOOLS="$SDK/build-tools/35.0.0"
for f in "$PLATFORM" "$TOOLS/aapt2" "$TOOLS/d8" "$TOOLS/zipalign" "$TOOLS/apksigner"; do [[ -f "$f" ]] || { echo "Missing $f" >&2; exit 2; }; done
for t in java javac jar keytool python3; do command -v "$t" >/dev/null || { echo "Missing $t" >&2; exit 2; }; done
OUT="$PWD/build-offline"; rm -rf "$OUT/classes" "$OUT/dex"; mkdir -p "$OUT/classes" "$OUT/dex"
rm -f "$OUT/dex/"*.dex
python3 - "$OUT/AndroidManifest.xml" <<'PY'
import os,sys,xml.etree.ElementTree as E
E.register_namespace('android','http://schemas.android.com/apk/res/android')
t=E.parse('app/src/main/AndroidManifest.xml'); t.getroot().set('package',os.environ.get('PIXSEL_PACKAGE','com.pixsel.link.lab18l')); t.write(sys.argv[1],encoding='utf-8',xml_declaration=True)
PY
find app/src/main/java -name '*.java' -print0 | xargs -0 javac --release 8 -classpath "$PLATFORM" -d "$OUT/classes"
jar cf "$OUT/classes.jar" -C "$OUT/classes" .
"$TOOLS/d8" --lib "$PLATFORM" --min-api 31 --output "$OUT/dex" "$OUT/classes.jar"
"$TOOLS/aapt2" link -I "$PLATFORM" --manifest "$OUT/AndroidManifest.xml" --min-sdk-version 31 --target-sdk-version 35 --version-code 1 --version-name 0.1-lab18l -o "$OUT/unsigned.apk"
python3 - "$OUT" <<'PY'
import pathlib,sys,zipfile
p=pathlib.Path(sys.argv[1]); dex=list(p.glob('dex/*.dex')); assert dex
with zipfile.ZipFile(p/'unsigned.apk','a',compression=zipfile.ZIP_DEFLATED) as z:
 for f in dex: z.write(f,f.name)
PY
"$TOOLS/zipalign" -f 4 "$OUT/unsigned.apk" "$OUT/aligned.apk"
KEY="${PIXSEL_DEBUG_KEYSTORE:-$OUT/debug.keystore}"
if [[ ! -f "$KEY" ]]; then keytool -genkeypair -keystore "$KEY" -storepass android -keypass android -alias androiddebugkey -dname 'CN=Android Debug,O=Pixsel Studios,C=GB' -keyalg RSA -keysize 2048 -validity 10000; fi
"$TOOLS/apksigner" sign --ks "$KEY" --ks-key-alias androiddebugkey --ks-pass pass:android --key-pass pass:android --out "$OUT/Pixsel_Link_Lab18L_Diagnostic.apk" "$OUT/aligned.apk"
"$TOOLS/apksigner" verify --verbose "$OUT/Pixsel_Link_Lab18L_Diagnostic.apk"
echo "Built $OUT/Pixsel_Link_Lab18L_Diagnostic.apk (experimental debug build)."
