#!/usr/bin/env python3
"""W20: androguard analysis of the NC Hilt/Dagger injection chain.
Root: UninitializedPropertyAccessException 'lateinit property accountManager
has not been initialized' at LauncherActivity.getAccountManager.
Goal: map the full injection chain (who sets accountManager, which class
constructs the components, what runs before super.onCreate)."""
import sys
from androguard.core.apk import APK
from androguard.core.dex import DEX

APK_PATH = '/home/z/my-project/upload/com.nextcloud.client_350000290.apk'

TARGETS = [
    'LauncherActivity',
    'MainApp',
    'DaggerAppComponent',
    'Hilt_MainApp',
    'Hilt_LauncherActivity',
    'AccountManager',
]

def find_class_name(dex, sub):
    """Return full class names containing `sub`."""
    out = []
    for c in dex.get_classes():
        n = c.get_name()
        if sub.lower() in n.lower():
            out.append(n)
    return out

def dump_method(dex, cls_sub, meth_sub, max_lines=80):
    for c in dex.get_classes():
        cn = c.get_name()
        if cls_sub.lower() not in cn.lower():
            continue
        for m in c.get_methods():
            mn = m.get_name()
            if meth_sub.lower() not in mn.lower():
                continue
            print(f"\n=== {cn} -> {mn}{m.get_descriptor()} ===")
            try:
                code = m.get_code()
                if code is None:
                    print("  (abstract/native)")
                    continue
                for ins in code.get_bc().get_instructions():
                    print('  ', ins.get_name(), ins.get_output())
            except Exception as e:
                print('  ERR', e)

def main():
    apk = APK(APK_PATH)
    for dex_bytes in apk.get_all_dex():
        dex = DEX(dex_bytes)
        # locate classes of interest in this dex
        for t in ['LauncherActivity;', 'Hilt_MainApp;', 'DaggerAppComponent']:
            names = find_class_name(dex, t.rstrip(';'))
            if names:
                print(f"[dex with {t}]: {names[:6]}")

    print("\n########## LauncherActivity methods ##########")
    for dex_bytes in apk.get_all_dex():
        dex = DEX(dex_bytes)
        dump_method(dex, 'LauncherActivity;', 'getAccountManager', 40)
        dump_method(dex, 'LauncherActivity;', 'openNextScreen', 60)
        dump_method(dex, 'LauncherActivity;', 'onCreate', 120)

if __name__ == '__main__':
    main()
