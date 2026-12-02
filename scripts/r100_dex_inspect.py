#!/usr/bin/env python3
"""Clean DEX inspector: find classes related to IUsageUpdateService /
IUsageUpdateCallback and dump their method tables + key bytecode."""
import struct, zipfile

dex = zipfile.ZipFile('/tmp/cpustats_26.apk').read('classes.dex')
u1 = lambda o: dex[o]
def u2(o): return struct.unpack_from('<H', dex, o)[0]
def u4(o): return struct.unpack_from('<I', dex, o)[0]
def uleb(o):
    r = 0; s = 0
    while True:
        b = dex[o]; o += 1
        r |= (b & 0x7f) << s; s += 7
        if not (b & 0x80): break
    return r, o

SIS = u4(0x38); SIO = u4(0x3c)
TIS = u4(0x40); TIO = u4(0x44)
MIS = u4(0x58); MIO = u4(0x5c)
CDS = u4(0x60); CDO = u4(0x64)

def get_string(idx):
    off = u4(SIO + 4*idx)
    n, p = uleb(off)
    return dex[p:p+n].decode('utf-8', 'replace')

def get_type(idx):
    return get_string(u2(TIO + 4*idx))

def method_name(idx):
    return get_string(u4(MIO + 8*idx + 4))

def method_cls(idx):
    return get_type(u2(MIO + 8*idx))

# 1. find classes whose name or interfaces mention IUsageUpdate
print('== classes touching IUsageUpdate ==')
rel = []
for ci in range(CDS):
    co = CDO + 32*ci
    cls_name = get_type(u4(co))
    n_if, p = uleb(co + 4 + 4 + 4)  # interfaces_off is at +8; read via u4
    ifaces_off = u4(co + 12)
    iface_names = []
    if ifaces_off:
        cnt = u4(ifaces_off)
        for k in range(cnt):
            iface_names.append(get_type(u2(ifaces_off + 4 + 2*k)))
    hay = cls_name + '|' + '|'.join(iface_names)
    if 'IUsageUpdate' in hay or 'UsageUpdateService' in cls_name:
        rel.append((cls_name, iface_names))
        print(f'  {cls_name}  implements={iface_names}')

# 2. dump method tables of the involved classes
print('\n== method tables ==')
for ci in range(CDS):
    co = CDO + 32*ci
    cls_name = get_type(u4(co))
    if cls_name not in [r[0] for r in rel]:
        continue
    print(f'--- {cls_name} ---')
    cdo2 = u4(co + 24)
    if not cdo2:
        continue
    sf, p = uleb(cdo2); inf, p = uleb(p); dm, p = uleb(p); vm, p = uleb(p)
    for _ in range(sf + inf):
        _, p = uleb(p); _, p = uleb(p)
    midx = 0
    for kind, cnt in (('direct', dm), ('virtual', vm)):
        for _ in range(cnt):
            d, p = uleb(p); acc, p = uleb(p)
            midx += d
            code, p = uleb(p)
            print(f'  {kind:7s} {method_name(midx):24s} acc={acc:#06x} code={code:#x}')
