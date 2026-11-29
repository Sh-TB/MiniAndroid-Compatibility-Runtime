#!/usr/bin/env python3
"""Post landing-receipt comments for the wave landings.
Reads receipt texts from t282_work/landing_waves/receipts/<file>.md,
replaces the [RESULT] marker with the campaign result, posts to the
mapped issue. Token via git credential fill."""
import json
import os
import subprocess
import sys
import urllib.request

REPO = "Sh-TB/MiniAndroid-Compatibility-Runtime"
RCPT = "/home/z/my-project/t282_work/landing_waves/receipts"

MAP = {
    "r575_w21.md": 575,
    "r619_fnew.md": 619,
    "r599_sysfs.md": 599,
    "r636_boolean.md": 636,
    "r717_followup.md": 717,
}


def token():
    out = subprocess.run(
        ["git", "credential", "fill"], cwd="/home/z/my-project",
        input="protocol=https\nhost=github.com\n\n",
        capture_output=True, text=True).stdout
    return next(ln.split("=", 1)[1] for ln in out.splitlines()
                if ln.startswith("password="))


def main():
    result = sys.argv[1] if len(sys.argv) > 1 else "64/65 PASS"
    tok = token()
    for fn, n in MAP.items():
        path = os.path.join(RCPT, fn)
        if not os.path.exists(path):
            print(f"skip {fn} (absent)")
            continue
        body = open(path).read().replace("[RESULT]", result)
        req = urllib.request.Request(
            f"https://api.github.com/repos/{REPO}/issues/{n}/comments",
            data=json.dumps({"body": body}).encode(),
            headers={"Authorization": f"Bearer {tok}",
                     "Accept": "application/vnd.github+json",
                     "User-Agent": "miniandroid-main-coder"},
            method="POST")
        with urllib.request.urlopen(req, timeout=30) as r:
            res = json.loads(r.read().decode())
        print(f"posted #{n}: comment {res['id']}")


if __name__ == "__main__":
    main()
