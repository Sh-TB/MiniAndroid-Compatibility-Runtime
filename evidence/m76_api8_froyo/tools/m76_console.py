#!/usr/bin/env python3
"""m76_console.py — robust authenticated emulator-console client for the M76
Froyo reference (QEMU1 25.2.5). Always run detached from the tool shell:
    setsid python3 m76_console.py "<console command>" [timeout_secs] > out 2>&1 &
Reads the private token from ~/.emulator_console_auth_token. Never prints it.
"""
import socket, sys, time

HOST, PORT = "127.0.0.1", 5558
TOK = open("/home/z/.emulator_console_auth_token").read().strip()

def main():
    cmd = sys.argv[1]
    tmo = float(sys.argv[2]) if len(sys.argv) > 2 else 20.0
    s = socket.create_connection((HOST, PORT), timeout=15)
    s.settimeout(1.0)
    def drain(t):
        end = time.time() + t
        out = b""
        while time.time() < end:
            try:
                d = s.recv(65536)
                if not d:
                    break
                out += d
            except socket.timeout:
                pass
            except Exception:
                break
        return out
    drain(2.0)  # banner
    s.sendall(f"auth {TOK}\n".encode())
    drain(2.0)
    s.sendall(cmd.encode() + b"\n")
    out = drain(tmo)
    sys.stdout.write(out.decode(errors="replace"))
    sys.stdout.write("\n[console rc] done\n")
    s.close()

if __name__ == "__main__":
    main()
