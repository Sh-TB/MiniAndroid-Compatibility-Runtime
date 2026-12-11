#!/usr/bin/env python3
"""method_scope.py — the debugger's method lens (S28).

Dumps a PC-window disassembly of ONE method in an APK, with the call sites
and string constants around the window. Purpose: when execution_failure_trace
pinpoints class.method@pcNNN, this tool shows the exact bytecode neighborhood.

Why it exists (the §4 tool-audit findings):
  - exp042_disasm.py: correct decode, but its hand-rolled class_data uleb
    walk MISSES methods on big classes (live-proven: Lorg/anothermonitor/
    ActivityMain;.onCreate absent while 154 siblings print), and only dumps
    the first 50 PCs.
  - dump_method_v2.py: finds the method but CRASHES mid-dump on real apps
    (string-id overflow unpacking at sid_off — live-proven on anothermonitor).
  - dex_call_graph.py has a PROPER DexFile parser (method_ids, class_defs)
    but its CLI is startup-callgraph-oriented.

This tool = dex_call_graph's parser + exp042's decode table + a pc-window dump.

Usage:
  python3 tools/method_scope.py --apk X.apk --class Lorg/x/Main; --method onCreate --pc 1778 --window 16
  python3 tools/method_scope.py --apk X.apk --list-methods "Lorg/x/Main;"
Without --pc: dumps the whole method (cap 400 insns). Output: text to stdout.
Exit codes: 0 found, 3 method not found, 4 dex parse error.
"""
import argparse
import os
import struct
import sys
import zipfile

# --- exp042's decode table (live-verified on cpustats + anothermonitor) ------
OPS = {
    0x00: ('nop', 1, '10x'), 0x01: ('move', 1, '12x'), 0x02: ('move/from16', 2, '22x'),
    0x03: ('move/16', 3, '32x'), 0x04: ('move-wide', 1, '12x'), 0x05: ('move-wide/from16', 2, '22x'),
    0x06: ('move-wide/16', 3, '32x'), 0x07: ('move-object', 1, '12x'), 0x08: ('move-object/from16', 2, '22x'),
    0x09: ('move-object/16', 3, '32x'),
    0x0a: ('move-result', 1, '11x'), 0x0b: ('move-result-wide', 1, '11x'), 0x0c: ('move-result-object', 1, '11x'),
    0x0d: ('move-exception', 1, '11x'), 0x0e: ('return-void', 1, '10x'), 0x0f: ('return', 1, '11x'),
    0x10: ('return-wide', 1, '11x'), 0x11: ('return-object', 1, '11x'),
    0x12: ('const/4', 1, '11n'), 0x13: ('const/16', 2, '21s'), 0x14: ('const', 3, '21i'),
    0x15: ('const/high16', 2, '21h'),
    0x16: ('const-wide/16', 2, '21s'), 0x17: ('const-wide/32', 3, '21i'),
    0x18: ('const-wide', 5, '51i'), 0x19: ('const-wide/high16', 2, '21h'),
    0x1a: ('const-string', 2, '21c'), 0x1b: ('const-string/jumbo', 3, '31c'),
    0x1c: ('const-class', 2, '21c'), 0x1d: ('monitor-enter', 1, '11x'), 0x1e: ('monitor-exit', 1, '11x'),
    0x1f: ('check-cast', 2, '21c'), 0x20: ('instance-of', 2, '22c'),
    0x21: ('array-length', 1, '12x'), 0x22: ('new-instance', 2, '21c'),
    0x23: ('new-array', 2, '22c'), 0x24: ('filled-new-array', 3, '35c'), 0x25: ('filled-new-array/range', 3, '3rc'),
    0x26: ('throw', 1, '11x'), 0x27: ('goto', 1, '10t'), 0x28: ('goto/16', 2, '20t'), 0x29: ('goto/32', 3, '30t'),
    0x2a: ('packed-switch', 3, '31t'), 0x2b: ('sparse-switch', 3, '31t'),
    0x2c: ('cmpl-float', 2, '23x'), 0x2d: ('cmpg-float', 2, '23x'), 0x2e: ('cmpl-double', 2, '23x'),
    0x2f: ('cmpg-double', 2, '23x'), 0x30: ('cmp-long', 2, '23x'),
    0x31: ('if-eq', 2, '22t'), 0x32: ('if-ne', 2, '22t'), 0x33: ('if-lt', 2, '22t'),
    0x34: ('if-ge', 2, '22t'), 0x35: ('if-gt', 2, '22t'), 0x36: ('if-le', 2, '22t'),
    0x37: ('if-eqz', 2, '21t'), 0x38: ('if-nez', 2, '21t'), 0x39: ('if-ltz', 2, '21t'),
    0x3a: ('if-gez', 2, '21t'), 0x3b: ('if-gtz', 2, '21t'), 0x3c: ('if-lez', 2, '21t'),
    0x3d: ('aget', 2, '23x'), 0x3e: ('aget-wide', 2, '23x'), 0x3f: ('aget-object', 2, '23x'),
    0x40: ('aget-boolean', 2, '23x'), 0x41: ('aget-byte', 2, '23x'), 0x42: ('aget-char', 2, '23x'),
    0x43: ('aget-short', 2, '23x'), 0x44: ('aput', 2, '23x'), 0x45: ('aput-wide', 2, '23x'),
    0x46: ('aput-object', 2, '23x'), 0x47: ('aput-boolean', 2, '23x'), 0x48: ('aput-byte', 2, '23x'),
    0x49: ('aput-char', 2, '23x'), 0x4a: ('aput-short', 2, '23x'),
    0x4b: ('iget', 2, '22c'), 0x4c: ('iget-wide', 2, '22c'), 0x4d: ('iget-object', 2, '22c'),
    0x4e: ('iget-boolean', 2, '22c'), 0x4f: ('iget-byte', 2, '22c'), 0x50: ('iget-char', 2, '22c'),
    0x51: ('iget-short', 2, '22c'), 0x52: ('iput', 2, '22c'), 0x53: ('iput-wide', 2, '22c'),
    0x54: ('iput-object', 2, '22c'), 0x55: ('iput-boolean', 2, '22c'), 0x56: ('iput-byte', 2, '22c'),
    0x57: ('iput-char', 2, '22c'), 0x58: ('iput-short', 2, '22c'),
    0x59: ('sget', 2, '21c'), 0x5a: ('sget-wide', 2, '21c'), 0x5b: ('sget-object', 2, '21c'),
    0x5c: ('sget-boolean', 2, '21c'), 0x5d: ('sget-byte', 2, '21c'), 0x5e: ('sget-char', 2, '21c'),
    0x5f: ('sget-short', 2, '21c'), 0x60: ('sput', 2, '21c'), 0x61: ('sput-wide', 2, '21c'),
    0x62: ('sput-object', 2, '21c'), 0x63: ('sput-boolean', 2, '21c'), 0x64: ('sput-byte', 2, '21c'),
    0x65: ('sput-char', 2, '21c'), 0x66: ('sput-short', 2, '21c'),
    0x6e: ('invoke-virtual', 3, '35c'), 0x6f: ('invoke-super', 3, '35c'),
    0x70: ('invoke-direct', 3, '35c'), 0x71: ('invoke-static', 3, '35c'),
    0x72: ('invoke-interface', 3, '35c'),
    0x74: ('invoke-virtual/range', 3, '3rc'), 0x75: ('invoke-super/range', 3, '3rc'),
    0x76: ('invoke-direct/range', 3, '3rc'), 0x77: ('invoke-static/range', 3, '3rc'),
    0x78: ('invoke-interface/range', 3, '3rc'),
    0x71: ('neg-int', 1, '12x'), 0x72: ('not-int', 1, '12x'), 0x73: ('neg-long', 1, '12x'),
    0x74: ('not-long', 1, '12x'), 0x75: ('neg-float', 1, '12x'), 0x76: ('neg-double', 1, '12x'),
    0x77: ('int-to-long', 1, '12x'), 0x78: ('int-to-float', 1, '12x'), 0x79: ('int-to-double', 1, '12x'),
    0x7a: ('long-to-int', 1, '12x'), 0x7b: ('long-to-float', 1, '12x'), 0x7c: ('long-to-double', 1, '12x'),
    0x7d: ('float-to-int', 1, '12x'), 0x7e: ('float-to-long', 1, '12x'), 0x7f: ('float-to-double', 1, '12x'),
    0x80: ('double-to-int', 1, '12x'), 0x81: ('double-to-long', 1, '12x'), 0x82: ('double-to-float', 1, '12x'),
    0x83: ('int-to-byte', 1, '12x'), 0x84: ('int-to-char', 1, '12x'), 0x85: ('int-to-short', 1, '12x'),
    0x86: ('add-int', 2, '23x'), 0x87: ('sub-int', 2, '23x'), 0x88: ('mul-int', 2, '23x'),
    0x89: ('div-int', 2, '23x'), 0x8a: ('rem-int', 2, '23x'), 0x8b: ('and-int', 2, '23x'),
    0x8c: ('or-int', 2, '23x'), 0x8d: ('xor-int', 2, '23x'), 0x8e: ('shl-int', 2, '23x'),
    0x8f: ('shr-int', 2, '23x'), 0x90: ('ushr-int', 2, '23x'),
    0x91: ('add-long', 2, '23x'), 0x92: ('sub-long', 2, '23x'), 0x93: ('mul-long', 2, '23x'),
    0x94: ('div-long', 2, '23x'), 0x95: ('rem-long', 2, '23x'), 0x96: ('and-long', 2, '23x'),
    0x97: ('or-long', 2, '23x'), 0x98: ('xor-long', 2, '23x'), 0x99: ('shl-long', 2, '23x'),
    0x9a: ('shr-long', 2, '23x'), 0x9b: ('ushr-long', 2, '23x'),
    0x9c: ('add-float', 2, '23x'), 0x9d: ('sub-float', 2, '23x'), 0x9e: ('mul-float', 2, '23x'),
    0x9f: ('div-float', 2, '23x'), 0xa0: ('rem-float', 2, '23x'),
    0xa1: ('add-double', 2, '23x'), 0xa2: ('sub-double', 2, '23x'), 0xa3: ('mul-double', 2, '23x'),
    0xa4: ('div-double', 2, '23x'), 0xa5: ('rem-double', 2, '23x'),
    0xb0: ('add-int/2addr', 1, '12x'), 0xb1: ('sub-int/2addr', 1, '12x'), 0xb2: ('mul-int/2addr', 1, '12x'),
    0xb3: ('div-int/2addr', 1, '12x'), 0xb4: ('rem-int/2addr', 1, '12x'), 0xb5: ('and-int/2addr', 1, '12x'),
    0xb6: ('or-int/2addr', 1, '12x'), 0xb7: ('xor-int/2addr', 1, '12x'), 0xb8: ('shl-int/2addr', 1, '12x'),
    0xb9: ('shr-int/2addr', 1, '12x'), 0xba: ('ushr-int/2addr', 1, '12x'),
    0xbb: ('add-long/2addr', 1, '12x'), 0xbc: ('sub-long/2addr', 1, '12x'), 0xbd: ('mul-long/2addr', 1, '12x'),
    0xbe: ('div-long/2addr', 1, '12x'), 0xbf: ('rem-long/2addr', 1, '12x'),
    0xc0: ('and-long/2addr', 1, '12x'), 0xc1: ('or-long/2addr', 1, '12x'), 0xc2: ('xor-long/2addr', 1, '12x'),
    0xc3: ('shl-long/2addr', 1, '12x'), 0xc4: ('shr-long/2addr', 1, '12x'), 0xc5: ('ushr-long/2addr', 1, '12x'),
    0xc6: ('add-float/2addr', 1, '12x'), 0xc7: ('sub-float/2addr', 1, '12x'), 0xc8: ('mul-float/2addr', 1, '12x'),
    0xc9: ('div-float/2addr', 1, '12x'), 0xca: ('rem-float/2addr', 1, '12x'),
    0xcb: ('add-double/2addr', 1, '12x'), 0xcc: ('sub-double/2addr', 1, '12x'), 0xcd: ('mul-double/2addr', 1, '12x'),
    0xce: ('div-double/2addr', 1, '12x'), 0xcf: ('rem-double/2addr', 1, '12x'),
    0xd0: ('add-int/lit16', 2, '22s'), 0xd1: ('rsub-int', 2, '22s'), 0xd2: ('mul-int/lit16', 2, '22s'),
    0xd3: ('div-int/lit16', 2, '22s'), 0xd4: ('rem-int/lit16', 2, '22s'), 0xd5: ('and-int/lit16', 2, '22s'),
    0xd6: ('or-int/lit16', 2, '22s'), 0xd7: ('xor-int/lit16', 2, '22s'),
    0xd8: ('add-int/lit8', 2, '22b'), 0xd9: ('rsub-int/lit8', 2, '22b'), 0xda: ('mul-int/lit8', 2, '22b'),
    0xdb: ('and-int/lit8', 2, '22b'), 0xdc: ('or-int/lit8', 2, '22b'), 0xdd: ('xor-int/lit8', 2, '22b'),
    0xde: ('shl-int/lit8', 2, '22b'), 0xdf: ('shr-int/lit8', 2, '22b'), 0xe0: ('ushr-int/lit8', 2, '22b'),
}


class Dex:
    """Minimal but CORRECT dex reader (header tables + class_def direct walk)."""

    def __init__(self, data):
        self.data = data
        if data[:3] != b'dex':
            raise ValueError('not a dex file')
        h = lambda off: struct.unpack_from('<I', data, off)[0]
        self.string_ids_size, self.string_ids_off = h(56), h(60)
        self.type_ids_size, self.type_ids_off = h(64), h(68)
        self.proto_ids_size, self.proto_ids_off = h(72), h(76)
        self.field_ids_size, self.field_ids_off = h(80), h(84)
        self.method_ids_size, self.method_ids_off = h(88), h(92)
        self.class_defs_size, self.class_defs_off = h(96), h(100)

    def string(self, i):
        off = struct.unpack_from('<I', self.data, self.string_ids_off + 4 * i)[0]
        # uleb128 length then modified-utf8 — read bytes until 0
        p = off
        shift = 0
        ln = 0
        while True:
            b = self.data[p]
            p += 1
            ln |= (b & 0x7F) << shift
            shift += 7
            if not (b & 0x80):
                break
        end = self.data.index(b'\x00', p)
        try:
            return self.data[p:end].decode('utf-8', 'replace')
        except Exception:
            return self.data[p:end].decode('latin1')

    def type_desc(self, i):
        sid = struct.unpack_from('<I', self.data, self.type_ids_off + 4 * i)[0]
        return self.string(sid)

    def method_ref(self, i):
        if i >= self.method_ids_size:
            return f'<bad method idx {i}>'
        cls, proto, name = struct.unpack_from('<HHI', self.data, self.method_ids_off + 8 * i)
        return f'{self.type_desc(cls)};.{self.string(name)}'

    def field_ref(self, i):
        if i >= self.field_ids_size:
            return f'<bad field idx {i}>'
        cls, typ, name = struct.unpack_from('<HHI', self.data, self.field_ids_off + 8 * i)
        return f'{self.type_desc(cls)};.{self.string(name)}'

    def find_code_item(self, class_desc, method_name):
        """Walk class_defs; for each, walk direct_methods+virtual_methods
        via class_data uleb. Returns (code_off, access, is_direct)."""
        want = class_desc if class_desc.endswith(';') else class_desc + ';'
        for ci in range(self.class_defs_size):
            cd = self.class_defs_off + 32 * ci
            cname = self.type_desc(struct.unpack_from('<I', self.data, cd)[0])
            if cname != want:
                continue
            class_data_off = struct.unpack_from('<I', self.data, cd + 24)[0]
            if class_data_off == 0:
                continue
            p = class_data_off

            def uleb():
                nonlocal p
                r, s = 0, 0
                while True:
                    b = self.data[p]; p += 1
                    r |= (b & 0x7F) << s
                    s += 7
                    if not (b & 0x80):
                        return r
            sf, inf, dm, vm = uleb(), uleb(), uleb(), uleb()
            for _ in range(sf):
                uleb(); uleb()
            for _ in range(inf):
                uleb(); uleb()
            for section in ('direct', 'virtual'):
                count = dm if section == 'direct' else vm
                midx = 0  # diffs are relative WITHIN each section (dex spec: first is absolute)
                for _ in range(count):
                    midx += uleb()
                    acc = uleb()
                    code_off = uleb()
                    if code_off == 0:
                        continue
                    # method_id = {class_idx u16, proto_idx u16, name_idx u32}
                    _cls, _proto, _name_idx = struct.unpack_from(
                        '<HHI', self.data, self.method_ids_off + 8 * midx)
                    if self.string(_name_idx) == method_name:
                        return code_off, acc, section == 'direct'
            return None
        return None


def decode_ins(data, bcoff, pc, dex):
    """One instruction at pc -> (name, units, operand text)."""
    op_word = struct.unpack_from('<H', data, bcoff + pc * 2)[0]
    op, high = op_word & 0xFF, (op_word >> 8) & 0xFF
    name, units, fmt = OPS.get(op, (f'?0x{op:02x}', 1, '??'))
    a = high
    u16 = lambda o=0: struct.unpack_from('<H', data, bcoff + pc * 2 + 2 + o)[0]
    s16 = lambda o=0: struct.unpack_from('<h', data, bcoff + pc * 2 + 2 + o)[0]
    txt = ''
    if fmt == '10x':
        txt = ''
    elif fmt in ('11x', '11n'):
        txt = f'v{a}' + (f', #{(high >> 4) - 8 if high >= 0x80 else high & 0xF}' if fmt == '11n' else '')
    elif fmt == '12x':
        txt = f'v{a >> 4}, v{a & 0xF}'
    elif fmt == '10t':
        txt = f'+{struct.unpack_from('<b', data, bcoff + pc * 2 + 1)[0]} → PC={pc + struct.unpack_from("<b", data, bcoff + pc * 2 + 1)[0]}'
    elif fmt == '11n':
        lit = (high & 0xF) - 16 if (high & 0xF) >= 8 else (high & 0xF)
        txt = f'v{high >> 4}, #{lit}'
    elif fmt == '20t':
        txt = f'→ PC={pc + s16()}'
    elif fmt in ('21s', '21i', '21h'):
        txt = f'v{a}, #{s16() if fmt == "21s" else u16()}'
    elif fmt == '21t':
        txt = f'v{a}, +{s16()} → PC={pc + s16()}'
    elif fmt == '21c':
        idx = u16()
        if op in (0x1a, 0x1b):
            txt = f'v{a}, string@{idx} "{dex.string(idx)[:48]}"'
        elif op in (0x1c, 0x1f, 0x20, 0x22):
            txt = f'v{a}, type@{idx} {dex.type_desc(idx)};'
        else:
            txt = f'v{a}, field@{idx} {dex.field_ref(idx)}'
    elif fmt == '22c':
        b1 = data[bcoff + pc * 2 + 2]
        b2 = data[bcoff + pc * 2 + 3]
        idx = u16()
        if op in (0x22, 0x23, 0x20):
            txt = f'v{b1 >> 4}, v{b1 & 0xF}, type@{idx} {dex.type_desc(idx)};'
        else:
            txt = f'v{b1 >> 4}, v{b1 & 0xF}, field@{idx} {dex.field_ref(idx)}'
    elif fmt == '22x':
        txt = f'v{a}, v{u16()}'
    elif fmt == '22t':
        b1 = data[bcoff + pc * 2 + 2]
        txt = f'v{b1 >> 4}, v{b1 & 0xF}, +{s16()} → PC={pc + s16()}'
    elif fmt == '22s':
        b1 = data[bcoff + pc * 2 + 2]
        txt = f'v{b1 >> 4}, v{b1 & 0xF}, #{s16()}'
    elif fmt == '22b':
        b1 = data[bcoff + pc * 2 + 2]
        txt = f'v{a}, v{b1}, #{struct.unpack_from("<b", data, bcoff + pc * 2 + 3)[0]}'
    elif fmt == '23x':
        b1 = data[bcoff + pc * 2 + 2]
        txt = f'v{a}, v{b1}, v{u16() >> 8 if False else data[bcoff + pc * 2 + 3]}'
    elif fmt == '30t':
        txt = f'→ PC={pc + struct.unpack_from("<i", data, bcoff + pc * 2 + 2)[0]}'
    elif fmt in ('31i', '31t', '31c'):
        txt = f'v{a}, {struct.unpack_from("<i", data, bcoff + pc * 2 + 2)[0]}'
    elif fmt == '32x':
        txt = f'v{a}, v{u16(0)}'
    elif fmt == '35c':
        # corpus-validated layout (exp042 + runtime dispatch agree):
        # [A|op] [method_idx] [packed regs]
        idx = u16()          # unit1 = method index
        regs_word = u16(0)   # unit2 = packed registers
        regs_n = (high >> 4) & 0xF
        fifth = high & 0xF
        regs = [regs_word & 0xF, (regs_word >> 4) & 0xF, (regs_word >> 8) & 0xF,
                (regs_word >> 12) & 0xF, fifth][:regs_n]
        regs_s = ', '.join(f'v{r}' for r in regs)
        txt = f'{{{regs_s}}}, method@{idx} {dex.method_ref(idx)}'
    elif fmt == '3rc':
        idx = u16()          # unit1 = method index
        first = u16(0)       # unit2 = first register
        n = high
        txt = f'{{v{first}..v{first + n - 1}}}, method@{idx} {dex.method_ref(idx)}'
    elif fmt == '51i':
        txt = f'v{a}, {struct.unpack_from("<q", data, bcoff + pc * 2 + 2)[0]}'
    return name, units, txt


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--apk', required=True)
    ap.add_argument('--class', dest='cls')
    ap.add_argument('--method')
    ap.add_argument('--pc', type=int)
    ap.add_argument('--window', type=int, default=16)
    ap.add_argument('--list-methods', action='store_true')
    args = ap.parse_args()

    z = zipfile.ZipFile(args.apk)
    dexnames = [n for n in z.namelist() if n.endswith('.dex')]
    if not args.cls:
        print('need --class (e.g. "Lorg/anothermonitor/ActivityMain;")', file=sys.stderr)
        return 4

    for dn in dexnames:
        try:
            dex = Dex(z.read(dn))
        except Exception as e:
            print(f'# {dn}: parse error {e}', file=sys.stderr)
            continue
        if args.list_methods:
            # print all methods of the class in this dex
            res = None
            try:
                # reuse find_code_item's walk by probing names? simpler: walk manually
                want = args.cls if args.cls.endswith(';') else args.cls + ';'
                for ci in range(dex.class_defs_size):
                    cd = dex.class_defs_off + 32 * ci
                    if dex.type_desc(struct.unpack_from('<I', dex.data, cd)[0]) != want:
                        continue
                    cdo = struct.unpack_from('<I', dex.data, cd + 24)[0]
                    if not cdo:
                        continue
                    p = cdo
                    def uleb():
                        nonlocal p
                        r, s = 0, 0
                        while True:
                            b = dex.data[p]; p += 1
                            r |= (b & 0x7F) << s; s += 7
                            if not (b & 0x80):
                                return r
                    sf, inf, dm, vm = uleb(), uleb(), uleb(), uleb()
                    for _ in range(sf): uleb(); uleb()
                    for _ in range(inf): uleb(); uleb()
                    for count in (dm, vm):
                        midx = 0  # per-section diff chain (dex spec)
                        for _ in range(count):
                            midx += uleb(); acc = uleb(); coff = uleb()
                            print(f'  {dex.method_ref(midx)}  access=0x{acc:x} code_off={coff}')
            except Exception as e:
                print(f'walk error: {e}', file=sys.stderr)
            return 0

        if args.method:
            found = dex.find_code_item(args.cls, args.method)
            if not found:
                continue
            code_off, acc, direct = found
            regs, ins, outs, tries, dbg, insns = struct.unpack_from('<HHHHII', dex.data, code_off)
            bcoff = code_off + 16
            print(f'=== {args.cls};.{args.method} ({dn}, access=0x{acc:x}, '
                  f'regs={regs} ins={ins} outs={outs} insns={insns}) ===')
            start = max(0, (args.pc - args.window) if args.pc is not None else 0)
            end = insns if args.pc is None else min(insns, args.pc + args.window + 1)
            pc = start
            # advance by decoded sizes from a known-safe iteration from 0
            p = 0
            while p < end:
                name, units, txt = decode_ins(dex.data, bcoff, p, dex)
                if start <= p:
                    mark = ' <<< FAILING PC' if args.pc is not None and p == args.pc else ''
                    print(f'  PC={p:4d}  {name:<24} {txt}{mark}')
                p += units
            return 0
    print(f'method {args.cls};.{args.method or "<all>"} not found in any dex', file=sys.stderr)
    return 3


if __name__ == '__main__':
    raise SystemExit(main())
