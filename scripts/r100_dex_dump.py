#!/usr/bin/env python3
"""Dump DEX bytecode for given method(s) — Le0/p;.onServiceConnected and
Le0/q; (the AIDL interface) + Le0/r; (the stub impl) method tables."""
import struct, sys, zlib

APK = '/tmp/cpustats_26.apk'
import zipfile
z = zipfile.ZipFile(APK)
dex = z.read('classes.dex')

def u4(o): return struct.unpack_from('<I', dex, o)[0]
def u2(o): return struct.unpack_from('<H', dex, o)[0]
def u1(o): return dex[o]

# header
string_ids_size = u4(0x38); string_ids_off = u4(0x3c)
type_ids_size = u4(0x40); type_ids_off = u4(0x44)
proto_ids_size = u4(0x48); proto_ids_off = u4(0x4c)
field_ids_size = u4(0x50); field_ids_off = u4(0x54)
method_ids_size = u4(0x58); method_ids_off = u4(0x5c)
class_defs_size = u4(0x60); class_defs_off = u4(0x64)

def get_string(idx):
    off = u4(string_ids_off + 4*idx)
    # uleb128 length
    p = off; result = 0; shift = 0
    while True:
        b = u1(p); p += 1
        result |= (b & 0x7f) << shift
        shift += 7
        if not (b & 0x80): break
    # MUTF-8 decode (approximate: latin-1 safe for ascii)
    raw = dex[p:p+result]
    return raw.decode('utf-8', 'replace')

def get_type(idx):
    return get_string(u2(type_ids_off + 4*idx))

def get_method(idx):
    mo = method_ids_off + 8*idx
    cls = get_type(u2(mo))
    name = get_string(u4(mo+4))
    return f'{cls}.{name}'

print(f'dex: {len(dex)} bytes, classes={class_defs_size}, methods={method_ids_size}')

targets = sys.argv[1:] if len(sys.argv) > 1 else ['Le0/p;', 'Le0/q;', 'Le0/r;']
for ci in range(class_defs_size):
    co = class_defs_off + 32*ci
    cls_idx = u4(co)
    cls_name = get_type(cls_idx)
    if cls_name not in targets:
        continue
    print(f'\n=== CLASS {cls_name} ===')
    class_data_off = u4(co + 24)
    if class_data_off == 0:
        print('  (no class data)'); continue
    p = class_data_off
    uleb_state = {'p': class_data_off}
    def uleb():
        r = 0; s = 0
        while True:
            b = u1(uleb_state['p']); uleb_state['p'] += 1
            r |= (b & 0x7f) << s; s += 7
            if not (b & 0x80): break
        return r
    static_f = uleb(); inst_f = uleb(); direct_m = uleb(); virtual_m = uleb()
    for _ in range(static_f + inst_f):
        uleb(); uleb()  # field_idx_diff, access_flags
    midx = 0
    for kind, count in (('direct', direct_m), ('virtual', virtual_m)):
        for _ in range(count):
            diff = uleb(); acc = uleb()
            midx += diff
            code_off = uleb()
            name = get_string(u4(method_ids_off + 8*midx + 4))
            print(f'  {kind} method {get_type(u2(method_ids_off+8*midx))}.{name} acc={acc:#x} code_off={code_off:#x}')
            if code_off:
                co2 = code_off
                insns_size = u4(co2 + 12)
                insns_off = co2 + 16
                # print first 40 code units as words for the onServiceConnected
                if 'onServiceConnected' in name:
                    n = min(insns_size, 80)
                    words = [u2(insns_off + 2*i) for i in range(n)]
                    print(f'    insns[{insns_size} units]: {" ".join(f"{w:04x}" for w in words)}')
