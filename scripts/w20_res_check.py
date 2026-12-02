#!/usr/bin/env python3
"""W20: check the real ARSC value of NC splash strings.
resid 0x7f130668 splashScreenBold, 0x7f130669 splashScreenNormal."""
import logging, zipfile
try:
    from loguru import logger as _lg; _lg.remove()
except Exception:
    pass
logging.disable(logging.CRITICAL)
from androguard.core.apk import APK

apk = APK('/home/z/my-project/upload/com.nextcloud.client_350000290.apk')
arp = apk.get_android_resources()
print("packages:", [p.get_name() for p in arp.packages])
res = apk.get_resource(0x7f130668)
print("splashScreenBold (0x7f130668):", repr(res))
res2 = apk.get_resource(0x7f130669)
print("splashScreenNormal (0x7f130669):", repr(res2))
