#!/usr/bin/env python3
"""sign_apk_v1.py — Android v1 (JAR) APK signing for the Froyo reference lab.
No JDK jarsigner in this sandbox (JRE only), so implement the spec directly:
  META-INF/MANIFEST.MF   SHA1-Digest per entry (uncompressed content)
  META-INF/CERT.SF       SHA1-Digest-Manifest + per-section digests
  META-INF/CERT.RSA      detached PKCS#7 (SHA1withRSA) over CERT.SF
Usage: sign_apk_v1.py <in.apk> <out.apk> <key.pem> <cert.pem>
"""
import sys, zipfile, hashlib, base64, subprocess, os

from cryptography import x509
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import rsa, padding
from cryptography.hazmat.primitives.serialization import pkcs7

def sha1_b64(data: bytes) -> str:
    return base64.b64encode(hashlib.sha1(data).digest()).decode()

def entry_section(name: str, digest: str) -> bytes:
    return ("Name: %s\r\nSHA1-Digest: %s\r\n\r\n" % (name, digest)).encode()

def main():
    src, dst, key_path, cert_path = sys.argv[1:5]
    key = serialization.load_pem_private_key(open(key_path, "rb").read(), None)
    cert = x509.load_pem_x509_certificate(open(cert_path, "rb").read())

    zin = zipfile.ZipFile(src, "r")
    names = [n for n in zin.namelist() if not n.startswith("META-INF/")]

    manifest_main = "Manifest-Version: 1.0\r\nCreated-By: 1.0 (MiniAndroid Reference Lab)\r\n\r\n".encode()
    manifest = manifest_main
    sections = []
    for n in names:
        data = zin.read(n)  # zipfile returns the uncompressed content
        sec = entry_section(n, sha1_b64(data))
        sections.append(sec)
        manifest += sec

    sf = ("Signature-Version: 1.0\r\n"
          "Created-By: 1.0 (MiniAndroid Reference Lab)\r\n"
          "SHA1-Digest-Manifest-Main-Attributes: %s\r\n"
          "SHA1-Digest-Manifest: %s\r\n\r\n"
          % (sha1_b64(manifest_main), sha1_b64(manifest)))
    sf = sf.encode()
    for sec in sections:
        sf += entry_section(sec.split(b"\r\n")[0][6:].decode(), sha1_b64(sec))

    sf_path = dst + ".sf.tmp"
    rsa_path = dst + ".rsa.tmp"
    open(sf_path, "wb").write(sf)
    subprocess.run(
        ["openssl", "cms", "-sign", "-in", sf_path, "-outform", "DER",
         "-out", rsa_path, "-signer", cert_path, "-inkey", key_path,
         "-md", "sha1", "-binary", "-noattr"],
        check=True)
    p7 = open(rsa_path, "rb").read()
    os.remove(sf_path)
    os.remove(rsa_path)

    zout = zipfile.ZipFile(dst, "w", zipfile.ZIP_DEFLATED)
    # Froyo's lazy JarFile verifier arms only when it walks the META-INF signature
    # entries, so they must come FIRST in the archive (matches jarsigner output).
    zout.writestr("META-INF/MANIFEST.MF", manifest)
    zout.writestr("META-INF/CERT.SF", sf)
    zout.writestr("META-INF/CERT.RSA", p7)
    for n in names:
        zout.writestr(n, zin.read(n))
    zout.close()
    print("signed:", dst)

if __name__ == "__main__":
    main()
