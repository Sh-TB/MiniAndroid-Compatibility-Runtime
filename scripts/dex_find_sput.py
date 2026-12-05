#!/usr/bin/env python3
# dex_find_sput.py — locate every method whose bytecode contains sput* on a
# target field (class + name), or sget* readers, from a classes.dex.
import struct, sys

def uleb(buf, off):
    r = 0; s = 0
    while True:
        b = buf[off]; off += 1
        r |= (b & 0x7F) << s
        if b < 0x80: return r, off
        s += 7

def read_dex(path):
    d = open(path, 'rb').read()
    def u32(o): return struct.unpack_from('<I', d, o)[0]
    string_ids = u32(0x38); string_off = u32(0x3C)
    type_ids = u32(0x40); type_off = u32(0x44)
    field_ids = u32(0x50); field_off = u32(0x54)
    method_ids = u32(0x58); method_off = u32(0x5C)
    class_defs = u32(0x60); class_off = u32(0x64)
    strs = []
    for i in range(string_ids):
        o = struct.unpack_from('<I', d, string_off + 4*i)[0]
        n, p = uleb(d, o)
        strs.append(d[p:p+n].decode('utf-8', 'replace'))
    types = [strs[struct.unpack_from('<I', d, type_off + 4*i)[0]] for i in range(type_ids)]
    fields = []
    for i in range(field_ids):
        cid, fid, nid = struct.unpack_from('<HHI', d, field_off + 8*i)
        fields.append((types[cid], strs[nid]))
    methods = []
    for i in range(method_ids):
        cid, mid, nid = struct.unpack_from('<HHI', d, method_off + 8*i)
        methods.append((types[cid], strs[nid]))
    return d, strs, types, fields, methods, class_defs, class_off

def scan(path, cls, fname):
    d, strs, types, fields, methods, class_defs, class_off = read_dex(path)
    want = [i for i, (c, n) in enumerate(fields) if c == cls and n == fname]
    print(f"field ids for {cls}.{fname}: {want}")
    for ci in range(class_defs):
        co = struct.unpack_from('<I', d, class_off + 32*ci)[0]
        cid = struct.unpack_from('<I', d, class_off + 32*ci)[0]  # type idx
        coff = struct.unpack_from('<I', d, class_off + 32*ci + 24)[0]
        if coff == 0: continue
        q = coff
        vals = []
        for c in range(4):
            v, q = uleb(d, q); vals.append(v)
        _sf, _if, dm_n, vm_n = vals
        midx = 0
        for kind, cnt in (('direct', dm_n), ('virtual', vm_n)):
            idx = 0
            for k in range(cnt):
                di, q = uleb(d, q); midx += di
                acc, q = uleb(d, q)
                code_off, q = uleb(d, q)
                mcls, mname = methods[midx] if midx < len(methods) else ('?', '?')
                if code_off == 0: continue
                insns = struct.unpack_from('<I', d, code_off + 12)[0]
                body = d[code_off + 16: code_off + 16 + insns*2]
                hits = []
                i = 0
                while i + 1 < len(body):
                    op = body[i]
                    if 0x67 <= op <= 0x6D:  # sput family
                        fi = struct.unpack_from('<H', body, i+2)[0]
                        if fi in want:
                            hits.append(('sput%02x' % op, fi))
                    elif 0x60 <= op <= 0x66:  # sget family
                        fi = struct.unpack_from('<H', body, i+2)[0]
                        if fi in want:
                            hits.append(('sget%02x' % op, fi))
                    i += 2
                if hits:
                    print(f"{cls} {kind} method {mname}: {hits}")
    print("(scan done)")

if __name__ == '__main__':
    scan(sys.argv[1], sys.argv[2], sys.argv[3])
