#!/bin/bash
# build_injector.sh — build + sign the PointerInjector APK for the API8 reference.
set -e
cd /home/z/my-project/scripts/m76_injector
PLATFORM=/home/z/asdk/platforms/android-8/android.jar
AAPT2=/tmp/my-project/tools/toolchain/aapt2
ECJ=/tmp/my-project/tools/toolchain/ecj.jar
R8=/tmp/my-project/tools/toolchain/r8.jar

rm -rf build && mkdir -p build/classes build/dex

echo '[1/5] aapt2 link'
$AAPT2 link -o build/base.apk --manifest AndroidManifest.xml -I $PLATFORM

echo '[2/5] ecj compile'
java -jar $ECJ -source 1.5 -target 1.5 -nowarn \
    -bootclasspath $PLATFORM \
    -d build/classes \
    src/com/miniandroid/injector/PointerInjector.java

echo '[3/5] r8 dex'
java -jar $R8 --release --min-api 3 --lib $PLATFORM \
    --output build/dex build/classes/com/miniandroid/injector/PointerInjector.class
ls -la build/dex/

echo '[4/5] package'
cp build/base.apk build/unsigned.apk
cd build/dex && zip -q ../unsigned.apk classes.dex && cd ../..

echo '[5/5] sign (v1)'
if [ ! -f key.pem ]; then
  python3 - <<'EOF'
from cryptography import x509
from cryptography.x509.oid import NameOID
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import rsa
import datetime
key = rsa.generate_private_key(public_exponent=65537, key_size=2048)
name = x509.Name([x509.NameAttribute(NameOID.COMMON_NAME, u"MiniAndroid Reference Lab")])
cert = (x509.CertificateBuilder()
        .subject_name(name).issuer_name(name)
        .public_key(key.public_key())
        .serial_number(x509.random_serial_number())
        .not_valid_before(datetime.datetime(2009, 1, 1))
        .not_valid_after(datetime.datetime(2049, 1, 1))
        .sign(key, hashes.SHA256()))
open('key.pem','wb').write(key.private_bytes(serialization.Encoding.PEM,
    serialization.PrivateFormat.PKCS8, serialization.NoEncryption()))
open('cert.pem','wb').write(cert.public_bytes(serialization.Encoding.PEM))
print('generated key+cert')
EOF
fi
python3 sign_apk_v1.py build/unsigned.apk PointerInjector.apk key.pem cert.pem
ls -la PointerInjector.apk
