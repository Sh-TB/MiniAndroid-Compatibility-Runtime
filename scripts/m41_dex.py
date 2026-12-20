#!/usr/bin/env python3
"""m41_dex.py — self-contained DEX tool for M41 frontier work.
Usage:
  m41_dex.py <apk> disasm <class-desc> <method> [max-lines]
  m41_dex.py <apk> strings <substring>          # find classes/methods referencing a string
  m41_dex.py <apk> xref <class-desc> <method>   # who calls this method
  m41_dex.py <apk> info <class-desc>            # class info: super, fields, methods
"""
import zipfile, struct, sys

OPS = {
    0x00: ('nop', '10x', 1), 0x01: ('move', '12x', 1), 0x02: ('move/from16', '22x', 2),
    0x03: ('move/16', '32x', 3), 0x04: ('move-wide', '12x', 1), 0x05: ('move-wide/from16', '22x', 2),
    0x06: ('move-wide/16', '32x', 3), 0x07: ('move-object', '12x', 1), 0x08: ('move-object/from16', '22x', 2),
    0x09: ('move-object/16', '32x', 3), 0x0a: ('move-result', '11x', 1), 0x0b: ('move-result-wide', '11x', 1),
    0x0c: ('move-result-object', '11x', 1), 0x0d: ('move-exception', '11x', 1),
    0x0e: ('return-void', '10x', 1), 0x0f: ('return', '11x', 1), 0x10: ('return-wide', '11x', 1),
    0x11: ('return-object', '11x', 1), 0x12: ('const/4', '11n', 1), 0x13: ('const/16', '21s', 2),
    0x14: ('const', '31i', 3), 0x15: ('const/high16', '21h', 2), 0x16: ('const-wide/16', '21s', 2),
    0x17: ('const-wide/32', '31i', 3), 0x18: ('const-wide', '51l', 5), 0x19: ('const-wide/high16', '21h', 2),
    0x1a: ('const-string', '21c', 2), 0x1b: ('const-string/jumbo', '31c', 3),
    0x1c: ('const-class', '21c', 2), 0x1d: ('monitor-enter', '11x', 1), 0x1e: ('monitor-exit', '11x', 1),
    0x1f: ('check-cast', '21c', 2), 0x20: ('instance-of', '22c', 2), 0x21: ('array-length', '12x', 1),
    0x22: ('new-instance', '21c', 2), 0x23: ('new-array', '22c', 2), 0x24: ('filled-new-array', '35c', 3),
    0x25: ('filled-new-array/range', '3rc', 3), 0x26: ('fill-array-data', '31t', 3), 0x27: ('throw', '11x', 1),
    0x28: ('goto', '10t', 1), 0x29: ('goto/16', '20t', 2), 0x2a: ('goto/32', '30t', 3),
    0x2b: ('packed-switch', '31t', 3), 0x2c: ('sparse-switch', '31t', 3),
    0x2d: ('cmpl-double', '23x', 2), 0x2e: ('cmpg-double', '23x', 2), 0x2f: ('cmpl-float', '23x', 2),
    0x30: ('cmpg-float', '23x', 2), 0x31: ('cmpl-long', '23x', 2), 0x32: ('cmpg-long', '23x', 2),
    0x33: ('if-eq', '22t', 2), 0x34: ('if-ne', '22t', 2), 0x35: ('if-lt', '22t', 2),
    0x36: ('if-ge', '22t', 2), 0x37: ('if-gt', '22t', 2), 0x38: ('if-le', '22t', 2),
    0x39: ('if-eqz', '21t', 2), 0x3a: ('if-nez', '21t', 2), 0x3b: ('if-ltz', '21t', 2),
    0x3c: ('if-gez', '21t', 2), 0x3d: ('if-gtz', '21t', 2), 0x3e: ('if-lez', '21t', 2),
    0x44: ('aget', '23x', 2), 0x45: ('aget-wide', '23x', 2), 0x46: ('aget-object', '23x', 2),
    0x47: ('aget-boolean', '23x', 2), 0x48: ('aget-byte', '23x', 2), 0x49: ('aget-char', '23x', 2),
    0x4a: ('aget-short', '23x', 2), 0x4b: ('aput', '23x', 2), 0x4c: ('aput-wide', '23x', 2),
    0x4d: ('aput-object', '23x', 2), 0x4e: ('aput-boolean', '23x', 2), 0x4f: ('aput-byte', '23x', 2),
    0x50: ('aput-char', '23x', 2), 0x51: ('aput-short', '23x', 2),
    0x52: ('iget', '22c', 2), 0x53: ('iget-wide', '22c', 2), 0x54: ('iget-object', '22c', 2),
    0x55: ('iget-boolean', '22c', 2), 0x56: ('iget-byte', '22c', 2), 0x57: ('iget-char', '22c', 2),
    0x58: ('iget-short', '22c', 2), 0x59: ('iput', '22c', 2), 0x5a: ('iput-wide', '22c', 2),
    0x5b: ('iput-object', '22c', 2), 0x5c: ('iput-boolean', '22c', 2), 0x5d: ('iput-byte', '22c', 2),
    0x5e: ('iput-char', '22c', 2), 0x5f: ('iput-short', '22c', 2),
    0x60: ('sget', '21c', 2), 0x61: ('sget-wide', '21c', 2), 0x62: ('sget-object', '21c', 2),
    0x63: ('sget-boolean', '21c', 2), 0x64: ('sget-byte', '21c', 2), 0x65: ('sget-char', '21c', 2),
    0x66: ('sget-short', '21c', 2), 0x67: ('sput', '21c', 2), 0x68: ('sput-wide', '21c', 2),
    0x69: ('sput-object', '21c', 2), 0x6a: ('sput-boolean', '21c', 2), 0x6b: ('sput-byte', '21c', 2),
    0x6c: ('sput-char', '21c', 2), 0x6d: ('sput-short', '21c', 2),
    0x6e: ('invoke-virtual', '35c', 3), 0x6f: ('invoke-super', '35c', 3), 0x70: ('invoke-direct', '35c', 3),
    0x71: ('invoke-static', '35c', 3), 0x72: ('invoke-interface', '35c', 3),
    0x74: ('invoke-virtual/range', '3rc', 3), 0x75: ('invoke-super/range', '3rc', 3),
    0x76: ('invoke-direct/range', '3rc', 3), 0x77: ('invoke-static/range', '3rc', 3),
    0x78: ('invoke-interface/range', '3rc', 3),
    0x7b: ('neg-int', '12x', 1), 0x7c: ('not-int', '12x', 1), 0x7d: ('neg-long', '12x', 1),
    0x7e: ('not-long', '12x', 1), 0x7f: ('neg-float', '12x', 1), 0x80: ('neg-double', '12x', 1),
    0x81: ('int-to-long', '12x', 1), 0x82: ('int-to-float', '12x', 1), 0x83: ('int-to-double', '12x', 1),
    0x84: ('long-to-int', '12x', 1), 0x85: ('long-to-float', '12x', 1), 0x86: ('long-to-double', '12x', 1),
    0x87: ('float-to-int', '12x', 1), 0x88: ('float-to-long', '12x', 1), 0x89: ('float-to-double', '12x', 1),
    0x8a: ('double-to-int', '12x', 1), 0x8b: ('double-to-long', '12x', 1), 0x8c: ('double-to-float', '12x', 1),
    0x8d: ('int-to-byte', '12x', 1), 0x8e: ('int-to-char', '12x', 1), 0x8f: ('int-to-short', '12x', 1),
    0x90: ('add-int', '23x', 2), 0x91: ('sub-int', '23x', 2), 0x92: ('mul-int', '23x', 2),
    0x93: ('div-int', '23x', 2), 0x94: ('rem-int', '23x', 2), 0x95: ('and-int', '23x', 2),
    0x96: ('or-int', '23x', 2), 0x97: ('xor-int', '23x', 2), 0x98: ('shl-int', '23x', 2),
    0x99: ('shr-int', '23x', 2), 0x9a: ('ushr-int', '23x', 2), 0x9b: ('add-long', '23x', 2),
    0x9c: ('sub-long', '23x', 2), 0x9d: ('mul-long', '23x', 2), 0x9e: ('div-long', '23x', 2),
    0x9f: ('rem-long', '23x', 2), 0xa0: ('and-long', '23x', 2), 0xa1: ('or-long', '23x', 2),
    0xa2: ('xor-long', '23x', 2), 0xa3: ('shl-long', '23x', 2), 0xa4: ('shr-long', '23x', 2),
    0xa5: ('ushr-long', '23x', 2), 0xa6: ('add-float', '23x', 2), 0xa7: ('sub-float', '23x', 2),
    0xa8: ('mul-float', '23x', 2), 0xa9: ('div-float', '23x', 2), 0xaa: ('rem-float', '23x', 2),
    0xab: ('add-double', '23x', 2), 0xac: ('sub-double', '23x', 2), 0xad: ('mul-double', '23x', 2),
    0xae: ('div-double', '23x', 2), 0xaf: ('rem-double', '23x', 2),
    0xb0: ('add-int/2addr', '12x', 1), 0xb1: ('sub-int/2addr', '12x', 1), 0xb2: ('mul-int/2addr', '12x', 1),
    0xb3: ('div-int/2addr', '12x', 1), 0xb4: ('rem-int/2addr', '12x', 1), 0xb5: ('and-int/2addr', '12x', 1),
    0xb6: ('or-int/2addr', '12x', 1), 0xb7: ('xor-int/2addr', '12x', 1), 0xb8: ('shl-int/2addr', '12x', 1),
    0xb9: ('shr-int/2addr', '12x', 1), 0xba: ('ushr-int/2addr', '12x', 1), 0xbb: ('add-long/2addr', '12x', 1),
    0xbc: ('sub-long/2addr', '12x', 1), 0xbd: ('mul-long/2addr', '12x', 1), 0xbe: ('div-long/2addr', '12x', 1),
    0xbf: ('rem-long/2addr', '12x', 1), 0xc0: ('and-long/2addr', '12x', 1), 0xc1: ('or-long/2addr', '12x', 1),
    0xc2: ('xor-long/2addr', '12x', 1), 0xc3: ('shl-long/2addr', '12x', 1), 0xc4: ('shr-long/2addr', '12x', 1),
    0xc5: ('ushr-long/2addr', '12x', 1), 0xc6: ('add-float/2addr', '12x', 1), 0xc7: ('sub-float/2addr', '12x', 1),
    0xc8: ('mul-float/2addr', '12x', 1), 0xc9: ('div-float/2addr', '12x', 1), 0xca: ('rem-float/2addr', '12x', 1),
    0xcb: ('add-double/2addr', '12x', 1), 0xcc: ('sub-double/2addr', '12x', 1), 0xcd: ('mul-double/2addr', '12x', 1),
    0xce: ('div-double/2addr', '12x', 1), 0xcf: ('rem-double/2addr', '12x', 1),
    0xd0: ('add-int/lit16', '22s', 2), 0xd1: ('rtype', '22s', 2), 0xd2: ('mul-int/lit16', '22s', 2),
    0xd3: ('div-int/lit16', '22s', 2), 0xd4: ('rem-int/lit16', '22s', 2), 0xd5: ('and-int/lit16', '22s', 2),
    0xd6: ('or-int/lit16', '22s', 2), 0xd7: ('xor-int/lit16', '22s', 2), 0xd8: ('add-int/lit8', '22b', 2),
    0xd9: ('rtype', '22b', 2), 0xda: ('mul-int/lit8', '22b', 2), 0xdb: ('div-int/lit8', '22b', 2),
    0xdc: ('rem-int/lit8', '22b', 2), 0xdd: ('and-int/lit8', '22b', 2), 0xde: ('or-int/lit8', '22b', 2),
    0xdf: ('xor-int/lit8', '22b', 2), 0xe0: ('shl-int/lit8', '22b', 2), 0xe1: ('shr-int/lit8', '22b', 2),
    0xe2: ('ushr-int/lit8', '22b', 2),
}

def read_uleb128(data, off):
    result = 0; shift = 0
    while True:
        b = data[off]; off += 1
        result |= (b & 0x7f) << shift
        if not (b & 0x80): break
        shift += 7
    return result, off

def read_mutf8(data, off):
    out = []
    while data[off] != 0:
        out.append(data[off]); off += 1
    return bytes(out).decode('utf-8', 'replace')

class Dex:
    def __init__(self, data):
        self.data = data
        (self.string_ids_size, self.string_ids_off) = struct.unpack_from('<II', data, 0x38)
        (self.type_ids_size, self.type_ids_off) = struct.unpack_from('<II', data, 0x40)
        (self.proto_ids_size, self.proto_ids_off) = struct.unpack_from('<II', data, 0x48)
        (self.field_ids_size, self.field_ids_off) = struct.unpack_from('<II', data, 0x50)
        (self.method_ids_size, self.method_ids_off) = struct.unpack_from('<II', data, 0x58)
        (self.class_defs_size, self.class_defs_off) = struct.unpack_from('<II', data, 0x60)
        self._strings = {}
        self._types = {}
    def str_(self, idx):
        if idx in self._strings: return self._strings[idx]
        off = struct.unpack_from('<I', self.data, self.string_ids_off + idx*4)[0]
        _, off2 = read_uleb128(self.data, off)
        s = read_mutf8(self.data, off2)
        self._strings[idx] = s
        return s
    def type_(self, idx):
        if idx in self._types: return self._types[idx]
        sidx = struct.unpack_from('<I', self.data, self.type_ids_off + idx*4)[0]
        t = self.str_(sidx)
        self._types[idx] = t
        return t
    def method_(self, idx):
        (cidx, pidx, nidx) = struct.unpack_from('<HHI', self.data, self.method_ids_off + idx*8)
        return (self.type_(cidx), self.str_(nidx), pidx)
    def field_(self, idx):
        (cidx, tidx, nidx) = struct.unpack_from('<HHI', self.data, self.field_ids_off + idx*8)
        return (self.type_(cidx), self.type_(tidx), self.str_(nidx))
    def proto_shorty(self, pidx):
        off = self.proto_ids_off + pidx*12
        sidx = struct.unpack_from('<I', self.data, off)[0]
        return self.str_(sidx)
    def class_def(self, ci):
        off = self.class_defs_off + ci*32
        (cidx, acc, super_idx, ifaces_off, src_idx, ann_off, cdata_off, svals_off) = struct.unpack_from('<IIIIIIII', self.data, off)
        d = dict(cls=self.type_(cidx), super=self.type_(super_idx) if super_idx != 0xffffffff else None,
                 access=acc, src=self.str_(src_idx) if src_idx != 0xffffffff else '?',
                 cdata_off=cdata_off)
        d['direct_off'] = d['virt_off'] = d['static_off'] = d['inst_off'] = 0
        if cdata_off:
            static_n, off2 = read_uleb128(self.data, cdata_off)
            inst_n, off2 = read_uleb128(self.data, off2)
            direct_n, off2 = read_uleb128(self.data, off2)
            virt_n, off2 = read_uleb128(self.data, off2)
            d['static_off'] = off2  # marker: parse lazily below
            d['_counts'] = (static_n, inst_n, direct_n, virt_n)
            d['_cd_start'] = cdata_off
        return d
    def methods_of(self, ci):
        """yield (kind, method_idx, access, code_off)"""
        cd = self.class_def(ci)
        if 'cdata_off' not in cd or not cd['cdata_off']:
            return
        data = self.data
        static_n, off = read_uleb128(data, cd['cdata_off'])
        inst_n, off = read_uleb128(data, off)
        direct_n, off = read_uleb128(data, off)
        virt_n, off = read_uleb128(data, off)
        # skip static fields
        fidx = 0
        for k in range(static_n):
            d_, off = read_uleb128(data, off); fidx += d_
            a_, off = read_uleb128(data, off)
        fidx = 0
        for k in range(inst_n):
            d_, off = read_uleb128(data, off); fidx += d_
            a_, off = read_uleb128(data, off)
        midx = 0
        for k in range(direct_n):
            d_, off = read_uleb128(data, off); midx += d_
            a_, off = read_uleb128(data, off)
            c_, off = read_uleb128(data, off)
            yield ('direct', midx, a_, c_)
        midx = 0
        for k in range(virt_n):
            d_, off = read_uleb128(data, off); midx += d_
            a_, off = read_uleb128(data, off)
            c_, off = read_uleb128(data, off)
            yield ('virtual', midx, a_, c_)
    def fields_of(self, ci):
        cd = self.class_def(ci)
        if not cd.get('cdata_off'):
            return
        data = self.data
        static_n, off = read_uleb128(data, cd['cdata_off'])
        inst_n, off = read_uleb128(data, off)
        direct_n, off = read_uleb128(data, off)
        virt_n, off = read_uleb128(data, off)
        fidx = 0
        for k in range(static_n):
            d_, off = read_uleb128(data, off); fidx += d_
            a_, off = read_uleb128(data, off)
            yield ('static', fidx, a_)
        fidx = 0
        for k in range(inst_n):
            d_, off = read_uleb128(data, off); fidx += d_
            a_, off = read_uleb128(data, off)
            yield ('instance', fidx, a_)

def load_dexes(apk):
    ds = []
    with zipfile.ZipFile(apk) as z:
        for name in sorted(z.namelist()):
            if name.endswith('.dex'):
                ds.append((name, Dex(z.read(name))))
    return ds

def decode_method(dex, code_off, max_lines=100000):
    regs, ins, outs, tries, dbg, insns_size = struct.unpack_from('<HHHHII', dex.data, code_off)
    blob = dex.data[code_off+16:code_off+16+insns_size*2]
    out = []
    i = 0
    lines = 0
    while i < len(blob) and lines < max_lines:
        op = blob[i]
        info = OPS.get(op)
        if info is None:
            out.append((i, f'??? 0x{op:02x}')); i += 2; lines += 1; continue
        name, fmt, sz = info
        txt = name
        try:
            u = blob[i:i+sz*2]
            if fmt == '21c' and name.startswith('const-string'):
                (idx,) = struct.unpack_from('<H', u, 2)
                txt += f' v{(u[1]>>4)&0xf}, string@"{dex.str_(idx)[:60]}"'
            elif fmt in ('21c','22c') and ('class' in name or 'instance-of' in name or 'new-' in name or 'cast' in name or name.startswith(('sget','sput','iget','iput')) or 'array' in name):
                idx = struct.unpack_from('<H', u, 2)[0]
                if name.startswith(('iget','iput')):
                    txt += f' v{(u[1]>>4)&0xf}, v{(u[1])&0xf}, field@{dex.field_(idx)}'
                elif name.startswith(('sget','sput')):
                    txt += f' v{(u[1]>>4)&0xf}, field@{dex.field_(idx)}'
                else:
                    txt += f' v{(u[1]>>4)&0xf}, type@{dex.type_(idx)}'
            elif fmt == '35c':
                (szb, g, idx) = struct.unpack_from('<BBH', u, 0)
                cnt = szb >> 4
                regs_txt = ','.join(str(((g >> (4*k)) & 0xf) + ((szb & 0xf) if False else 0)) for k in range(0))
                m = dex.method_(idx)
                # arg regs
                A, G = szb & 0xf, g
                args = []
                for k in range(cnt):
                    r = (G >> (4*k)) & 0xf
                    if k >= 4:
                        r = A + ((G >> 16) & 0xf if False else 0)
                    args.append(r)
                txt += f' {{v{A}..}} method@{m[0]};.{m[1]}'
            elif fmt == '3rc':
                (szb, first, idx) = struct.unpack_from('<BBH', u, 0)
                cnt = szb
                m = dex.method_(idx)
                txt += f' {{v{first}..v{first+cnt-1}}} method@{m[0]};.{m[1]}'
            elif fmt == '22t':
                (a, b, off) = struct.unpack_from('<BBh', u, 0)
                txt += f' v{a&0xf}, v{((a>>4)&0xf) if a>>4 else b&0xf}, +{off} → {i+off*2:04x}'
            elif fmt == '21t':
                (a, off) = struct.unpack_from('<Bh', u, 0)
                txt += f' v{a}, +{off} → {i+off*2:04x}'
            elif fmt == '10t':
                (off,) = struct.unpack_from('<b', u, 1)
                txt += f' +{off} → {i+off*2:04x}'
            elif fmt == '20t':
                (off,) = struct.unpack_from('<h', u, 0)
                txt += f' +{off} → {i+off*2:04x}'
        except Exception as e:
            txt += f' <decode-err {e}>'
        out.append((i, txt))
        i += sz*2
        lines += 1
    return regs, ins, out

def main():
    apk = sys.argv[1]; cmd = sys.argv[2]
    ds = load_dexes(apk)
    if cmd == 'disasm':
        tcls, tmeth = sys.argv[3], sys.argv[4]
        maxl = int(sys.argv[5]) if len(sys.argv) > 5 else 400
        for (name, dex) in ds:
            for ci in range(dex.class_defs_size):
                cd = dex.class_def(ci)
                if cd['cls'] != tcls: continue
                for (kind, midx, acc, co) in dex.methods_of(ci):
                    m = dex.method_(midx)
                    if m[1] != tmeth or co == 0: continue
                    regs, ins, lines = decode_method(dex, co, maxl)
                    print(f'=== {tcls};.{tmeth} [{kind}] regs={regs} ins={ins} (dex {name}) ===')
                    for (pc, txt) in lines:
                        print(f'  {pc:04x}: {txt}')
                    return
        print(f'{tcls};.{tmeth} not found')
    elif cmd == 'strings':
        sub = sys.argv[3]
        for (name, dex) in ds:
            for ci in range(dex.class_defs_size):
                cd = dex.class_def(ci)
                for (kind, midx, acc, co) in dex.methods_of(ci):
                    if co == 0: continue
                    regs, ins, outs, tries, dbg, insns_size = struct.unpack_from('<HHHHII', dex.data, co)
                    blob = dex.data[co+16:co+16+insns_size*2]
                    i = 0
                    while i < len(blob) - 3:
                        op = blob[i]
                        info = OPS.get(op)
                        if info is None: i += 2; continue
                        n, fmt, sz = info
                        if n == 'const-string':
                            (idx,) = struct.unpack_from('<H', blob, i+2)
                            try:
                                s = dex.str_(idx)
                                if sub in s:
                                    m = dex.method_(midx)
                                    print(f'{cd["cls"]} :: {m[0]};.{m[1]} → "{s[:70]}"')
                            except Exception: pass
                        i += sz*2
    elif cmd == 'xref':
        tcls, tmeth = sys.argv[3], sys.argv[4]
        target_ids = set()
        for (name, dex) in ds:
            for midx in range(dex.method_ids_size):
                m = dex.method_(midx)
                if m[0] == tcls and m[1] == tmeth:
                    target_ids.add((id(dex), midx))
        for (name, dex) in ds:
            for ci in range(dex.class_defs_size):
                cd = dex.class_def(ci)
                for (kind, midx, acc, co) in dex.methods_of(ci):
                    if co == 0: continue
                    regs, ins, outs, tries, dbg, insns_size = struct.unpack_from('<HHHHII', dex.data, co)
                    blob = dex.data[co+16:co+16+insns_size*2]
                    i = 0
                    while i < len(blob) - 3:
                        op = blob[i]
                        info = OPS.get(op)
                        if info is None: i += 2; continue
                        n, fmt, sz = info
                        if fmt in ('35c','3rc') and n.startswith('invoke'):
                            idx = struct.unpack_from('<H', blob, i+2)[0]
                            m = dex.method_(idx)
                            if m[0] == tcls and m[1] == tmeth:
                                caller = dex.method_(midx)
                                print(f'{cd["cls"]} -> {tcls};.{tmeth} caller={caller[0]};.{caller[1]} @pc=0x{i:x}')
                        i += sz*2
    elif cmd == 'info':
        tcls = sys.argv[3]
        for (name, dex) in ds:
            for ci in range(dex.class_defs_size):
                cd = dex.class_def(ci)
                if cd['cls'] != tcls: continue
                print(f'class {tcls} super={cd["super"]} src={cd["src"]} (dex {name})')
                for (kind, fidx, acc) in dex.fields_of(ci):
                    f = dex.field_(fidx)
                    print(f'  [{kind} field] {f[1]} {f[2]}')
                for (kind, midx, acc, co) in dex.methods_of(ci):
                    m = dex.method_(midx)
                    print(f'  [{kind} method] {m[1]} shorty={dex.proto_shorty(m[2])} code_off=0x{co:x}')
                return
        print(f'{tcls} not found')

if __name__ == '__main__':
    main()
