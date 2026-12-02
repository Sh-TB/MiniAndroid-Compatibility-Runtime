#!/usr/bin/env python3
"""Generic DEX method dumper: python3 r100_dex_dump2.py <apk> <class-descriptor>...
Prints each class's method table (name, proto, code size) and, for small
methods (<2000 bytes), the instruction word dump (hex + resolved string/type
refs inline). Written for the CORPUS-X triage (MemoGameDefaultImages)."""
import struct, sys, zipfile

def load(apk):
    z = zipfile.ZipFile(apk)
    dex = z.read('classes.dex')
    return dex

class Dex:
    def __init__(self, dex):
        self.d = dex
        u4 = lambda o: struct.unpack_from('<I', dex, o)[0]
        u2 = lambda o: struct.unpack_from('<H', dex, o)[0]
        self.u4, self.u2 = u4, u2
        self.string_ids = u4(0x38)
        self.string_offs = u4(0x3c)
        self.type_ids = u4(0x40)
        self.type_offs = u4(0x44)
        self.proto_ids = u4(0x48)
        self.proto_offs = u4(0x4c)
        self.field_ids = u4(0x50)
        self.field_offs = u4(0x54)
        self.method_ids = u4(0x58)
        self.method_offs = u4(0x5c)
        self.class_defs = u4(0x60)
        self.class_offs = u4(0x64)

    def uleb(self, o):
        result = 0
        shift = 0
        while True:
            b = self.d[o]
            o += 1
            result |= (b & 0x7f) << shift
            if not (b & 0x80):
                break
            shift += 7
        return result, o

    def string(self, idx):
        o = self.u4(self.string_offs + 4 * idx)
        _, o = self.uleb(o)  # utf16 length
        end = self.d.index(b'\x00', o)
        return self.d[o:end].decode('utf-8', 'replace')

    def type(self, idx):
        return self.string(self.u4(self.type_offs + 4 * idx))

    def method(self, idx):
        o = self.method_offs + 8 * idx
        cls = self.u2(o)
        proto = self.u2(o + 2)
        name = self.u4(o + 4)
        return self.type(cls), self.string(name)

    def field(self, idx):
        o = self.field_offs + 8 * idx
        cls = self.u2(o)
        name = self.u4(o + 4)
        return self.type(cls), self.string(name)

    def class_data(self, cls_desc):
        for i in range(self.class_defs):
            o = self.class_offs + 32 * i
            if self.type(self.u4(o)) == cls_desc:
                cdo = self.u4(o + 24)
                static_fields_n, cdo = self.uleb(cdo)
                inst_fields_n, cdo = self.uleb(cdo)
                direct_methods_n, cdo = self.uleb(cdo)
                virtual_methods_n, cdo = self.uleb(cdo)
                rows = []
                fidx = 0
                for _ in range(static_fields_n):
                    fi, cdo = self.uleb(cdo)
                    fidx += fi
                    acc, cdo = self.uleb(cdo)
                    rows.append(('sfield',) + self.field(fidx) + (acc,))
                fidx = 0
                for _ in range(inst_fields_n):
                    di, cdo = self.uleb(cdo)
                    idx += di
                    acc, cdo = self.uleb(cdo)
                    rows.append(('ifield',) + self.field(idx) + (acc,))
                idx = 0
                for _ in range(direct_methods_n):
                    mi, cdo = self.uleb(cdo)
                    idx += mi
                    acc, cdo = self.uleb(cdo)
                    code_off, cdo = self.uleb(cdo)
                    rows.append(('direct', self.method(mi)[1], acc, code_off))
                idx = 0
                for _ in range(virtual_methods_n):
                    mi, cdo = self.uleb(cdo)
                    idx += mi
                    acc, cdo = self.uleb(cdo)
                    code_off, cdo = self.uleb(cdo)
                    rows.append(('virtual', self.method(mi)[1], acc, code_off))
                return rows
        return None

    def code_words(self, code_off):
        # code_item: registers u2, ins u2, outs u2, tries u2, debug u4, insns u4
        o = code_off
        insns_size = self.u4(o + 12)
        words = [self.u4(o + 16 + 4 * k) for k in range(insns_size)]
        return words

def resolve(d, word):
    # best-effort: high-byte opcode heuristics for const-string (0x1a/0x1b)
    lo = word & 0xffff
    hi = (word >> 16) & 0xffff
    return None

if __name__ == '__main__':
    apk = sys.argv[1]
    d = Dex(load(apk))
    for cls in sys.argv[2:]:
        rows = d.class_data(cls)
        print(f'=== {cls}')
        if rows is None:
            print('  (not found in classes.dex)')
            continue
        for r in rows:
            if r[0] in ('direct', 'virtual'):
                name, acc, code_off = r[1], r[2], r[3]
                size = 'no-code' if code_off == 0 else str(d.u4(code_off + 12)) + ' insns'
                print(f'  {r[0]:8s} {name:20s} acc=0x{acc:04x} {size}')
                if code_off and d.u4(code_off + 12) <= 2600:
                    words = d.code_words(code_off)
                    # annotate const-string refs
                    parts = []
                    for w in words:
                        op = w & 0xff
                        if op in (0x1a, 0x1b):
                            idx = (w >> 16) & 0xffff
                            try:
                                parts.append(f'"{d.string(idx)}"')
                            except Exception:
                                pass
                        elif op == 0x22:
                            idx = (w >> 16) & 0xffff
                            try:
                                parts.append(f'type {d.type(idx)}')
                            except Exception:
                                pass
                    if parts:
                        print(f'    refs: {" ".join(parts[:14])}')
            else:
                print(f'  {r[0]:8s} {r[1]}:{r[2]} acc=0x{r[3]:04x}')
