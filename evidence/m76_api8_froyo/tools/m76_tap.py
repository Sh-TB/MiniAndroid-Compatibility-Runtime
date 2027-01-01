#!/usr/bin/env python3
"""m76_tap.py — touch/key input injection for the Froyo reference via the
authenticated emulator console ('event send' hardware events).
Run DETACHED: setsid python3 m76_tap.py tap|swipe|key|text ... > out 2>&1 &
"""
import socket, sys, time

HOST, PORT = "127.0.0.1", 5558
TOK = open("/home/z/.emulator_console_auth_token").read().strip()

def session():
    s = socket.create_connection((HOST, PORT), timeout=15)
    s.settimeout(1.0)
    def drain(t):
        end = time.time() + t; out = b""
        while time.time() < end:
            try:
                d = s.recv(65536)
                if not d: break
                out += d
            except socket.timeout: pass
            except Exception: break
        return out
    drain(2)
    s.sendall(f"auth {TOK}\n".encode()); drain(2)
    return s, drain

def send(s, drain, cmd, wait=6):
    s.sendall(cmd.encode() + b"\n")
    return drain(wait).decode(errors="replace")

def tap(s, drain, x, y, hold=0.25):
    down = f"event send EV_KEY:BTN_TOUCH:1 EV_ABS:ABS_X:{x} EV_ABS:ABS_Y:{y} EV_SYN:0:0"
    up = f"event send EV_KEY:BTN_TOUCH:0 EV_SYN:0:0"
    r1 = send(s, drain, down, 4)
    time.sleep(hold)
    r2 = send(s, drain, up, 4)
    return r1 + r2

def swipe(s, drain, x1, y1, x2, y2, steps=8, step_dt=0.08):
    send(s, drain, f"event send EV_KEY:BTN_TOUCH:1 EV_ABS:ABS_X:{x1} EV_ABS:ABS_Y:{y1} EV_SYN:0:0", 4)
    for i in range(1, steps + 1):
        x = x1 + (x2 - x1) * i // steps
        y = y1 + (y2 - y1) * i // steps
        send(s, drain, f"event send EV_ABS:ABS_X:{x} EV_ABS:ABS_Y:{y} EV_SYN:0:0", 2)
        time.sleep(step_dt)
    send(s, drain, f"event send EV_KEY:BTN_TOUCH:0 EV_SYN:0:0", 4)

def key(s, drain, code):
    return send(s, drain, f"event send EV_KEY:{code}:1 EV_SYN:0:0", 3) + \
           send(s, drain, f"event send EV_KEY:{code}:0 EV_SYN:0:0", 3)

def main():
    mode = sys.argv[1]
    s, drain = session()
    if mode == "tap":
        x, y = int(sys.argv[2]), int(sys.argv[3])
        hold = float(sys.argv[4]) if len(sys.argv) > 4 else 0.25
        out = tap(s, drain, x, y, hold)
    elif mode == "swipe":
        x1, y1, x2, y2 = map(int, sys.argv[2:6])
        swipe(s, drain, x1, y1, x2, y2)
        out = "swipe done"
    elif mode == "key":
        out = key(s, drain, sys.argv[2])
    else:
        out = "unknown mode"
    print(out)
    print("[tap rc] done")
    s.close()

if __name__ == "__main__":
    main()
