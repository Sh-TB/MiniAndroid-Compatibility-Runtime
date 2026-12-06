#!/usr/bin/env python3
"""PHASE 2 — application inventory for MASTER MISSION 3.

Extracts package, entry activities, native libs, and asset facts from every
APK under upload/ using androguard's in-process AXML parser (no host tools).
Writes docs/app_inventory.md (durable campaign artifact).
"""
import glob
import hashlib
import io
import zipfile

from androguard.core.bytecodes.axml import AXMLPrinter

OUT = "/home/z/my-project/docs/app_inventory.md"


def manifest_info(apk_path):
    try:
        z = zipfile.ZipFile(apk_path)
        axml = AXMLPrinter(z.read("AndroidManifest.xml")).get_xml().decode(
            "utf-8", "ignore")
    except Exception as e:
        return {"err": str(e)[:60]}
    info = {"err": None, "nlibs": 0, "libs": [], "nassets": 0}
    import re
    m = re.search(r'package="([^"]+)"', axml)
    info["pkg"] = m.group(1) if m else "?"
    v = re.search(r'android:versionName="([^"]*)"', axml)
    info["ver"] = v.group(1) if v else "?"
    acts = re.findall(r'<activity[^>]*android:name="([^"]+)"', axml)
    info["acts"] = acts[:4]
    la = re.search(r'android:name="([^"]+)"[^>]*/>\s*<intent-filter', axml)
    if not la:
        # entry = the activity followed by MAIN intent-filter (loose match)
        parts = axml.split("<intent-filter")
        if len(parts) > 1:
            prev = parts[0]
            names = re.findall(r'android:name="([^"]+)"', prev)
            if names:
                info["entry"] = names[-1]
    else:
        info["entry"] = la.group(1)
    try:
        libs = [n for n in z.namelist()
                if n.startswith("lib/") and n.endswith(".so")]
        info["nlibs"] = len(libs)
        info["libs"] = sorted({n.split("/")[-1] for n in libs})[:8]
        info["nassets"] = len([n for n in z.namelist()
                               if n.startswith("assets/")])
        info["sha"] = hashlib.sha256(open(apk_path, "rb").read()).hexdigest()[:16]
    except Exception:
        pass
    return info


def main():
    rows = []
    for apk in sorted(glob.glob("/home/z/my-project/upload/**/*.apk",
                                recursive=True)):
        name = apk.split("/")[-1]
        inf = manifest_info(apk)
        rows.append((name, inf))
    with open(OUT, "w", encoding="utf-8") as f:
        f.write("# Application inventory — MASTER MISSION 3 (PHASE 2)\n\n")
        f.write(f"Discovered {len(rows)} APKs under upload/.\n\n")
        f.write("| # | APK | Package | Ver | Entry | .so | assets | sha16 |\n")
        f.write("|---|-----|---------|-----|-------|-----|--------|-------|\n")
        for i, (name, inf) in enumerate(rows, 1):
            if inf.get("err"):
                f.write(f"| {i} | {name} | ERR {inf['err']} |\n")
                continue
            f.write(f"| {i} | {name} | {inf.get('pkg','?')} | "
                    f"{inf.get('ver','?')} | {inf.get('entry','?')[-44:]} | "
                    f"{inf.get('nlibs',0)} | {inf.get('nassets',0)} | "
                    f"{inf.get('sha','')} |\n")
        f.write("\n## Native libraries per app\n\n")
        for name, inf in rows:
            if inf.get("libs"):
                f.write(f"- **{name}**: {', '.join(inf['libs'])}\n")
    print(f"wrote {OUT} with {len(rows)} apps")
    for name, inf in rows[:30]:
        if inf.get("err"):
            print(name, "ERR", inf["err"])
        else:
            print(f"{name[:42]:42} {inf.get('pkg','?')[:46]:46} "
                  f"libs={inf.get('nlibs',0)} assets={inf.get('nassets',0)}")


if __name__ == "__main__":
    main()
