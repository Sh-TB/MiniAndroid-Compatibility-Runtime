#!/usr/bin/env python3
# dex_field_truth.py — PROPER dex instruction walk (width table) to answer:
#   1. the declared type of field <class>.<name>
#   2. every method that sput/sget's it (with the op + neighbours)
#   3. the full <clinit> of <class> (string consts + sputs) if present
import struct, sys

W = [1]*256
def _set(r, w):
    for o in r: W[o] = w
_set(range(0x00,0x0D), 1)                    # nop..move-object/16
_set(range(0x0D,0x12), 1)                    # move-result family (1)
_set(range(0x12,0x20), 1)                    # const/4 .. + 2addr binops
_set(range(0x20,0x23), 1)                    # 32lit 2addr
W[0x14]=2; W[0x15]=3; W[0x16]=1              # const/16, const, const/high16
W[0x17]=2; W[0x18]=5; W[0x19]=1              # const-wide/16, /32, /high16
W[0x1A]=2; W[0x1B]=3                         # const-string, /jumbo
_set(range(0x1C,0x1E), 2)                    # const-class, check-cast
_set(range(0x1E,0x21), 1)
W[0x21]=2; W[0x22]=2; W[0x23]=2              # instance-of, new-instance, new-array
W[0x24]=3; W[0x25]=3                         # filled-new-array (+range)
W[0x26]=3                                    # fill-array-data
W[0x27]=1                                    # throw
W[0x28]=1; W[0x29]=2; W[0x2A]=3              # goto, /16, /32
W[0x2B]=3; W[0x2C]=3                         # packed/sparse-switch
_set(range(0x2D,0x32), 2)                    # cmp*
_set(range(0x32,0x38), 2)                    # if-*
_set(range(0x38,0x3E), 2)
_set(range(0x44,0x52), 2)                    # aget/aput
_set(range(0x52,0x60), 2)                    # iget family
_set(range(0x60,0x6E), 2)                    # sget/sput family
_set(range(0x6E,0x73), 3)                    # invoke-kind
W[0x74]=3; W[0x75]=3; W[0x76]=3              # invoke-kind/range
_set(range(0x7B,0x90), 1)                    # unop + 2addr binops
_set(range(0x90,0xB0), 2)                    # binop
_set(range(0xB0,0xD0), 1)                    # 2addr
_set(range(0xD0,0xE3), 2)                    # lit16
_set(range(0xE3,0x100), 2)                   # lit8 (0xE3..0xF9) + unused
W[0xFA]=3                                    # invoke-polymorphic
W[0xFB]=3; W[0xFC]=3; W[0xFD]=3              # custom, method/static

def uleb(d, o):
    r = 0; s = 0
    while True:
        b = d[o]; o += 1
        r |= (b & 0x7F) << s
        if b < 0x80: return r, o
        s += 7

class Dex:
    def __init__(self, path):
        d = open(path,'rb').read(); self.d = d
        u = lambda o: struct.unpack_from('<I', d, o)[0]
        self.strs = []
        for i in range(u(0x38)):
            o = u(u(0x3C) + 4*i); n, p = uleb(d, o)
            self.strs.append(d[p:p+n].decode('utf-8','replace'))
        self.types = [self.strs[u(u(0x44)+4*i)] for i in range(u(0x40))]
        self.fields = []
        for i in range(u(0x50)):
            cid, t, nid = struct.unpack_from('<HHI', d, u(0x54)+8*i)
            self.fields.append((self.types[cid], self.types[t], self.strs[nid]))
        self.methods = []
        for i in range(u(0x58)):
            cid, p, nid = struct.unpack_from('<HHI', d, u(0x5C)+8*i)
            self.methods.append((self.types[cid], self.strs[nid], p))
        self.class_defs = u(0x60); self.class_off = u(0x64)

def dump_method(dex, code_off, label):
    d = dex.d
    regs, ins = struct.unpack_from('<HH', d, code_off)
    n = struct.unpack_from('<I', d, code_off+12)[0]
    body = d[code_off+16: code_off+16+n*2]
    out = [f"  {label}: regs={regs} ins={ins} units={n}"]
    i = 0
    while i < n:
        u0 = struct.unpack_from('<H', body, i*2)[0]
        op = u0 & 0xFF
        w = W[op]
        if op in (0x60,0x61,0x62,0x63,0x64,0x65,0x66,0x67,0x68,0x69,0x6A,0x6B,0x6C,0x6D):
            fi = struct.unpack_from('<H', body, i*2+2)[0]
            cls, typ, nm = dex.fields[fi]
            out.append(f"    @{i:04x} op={op:02x} {['sget','sget-wide','sget-object','sget-bool','sget-b','sget-c','sget-s','sput','sput-wide','sput-object','sput-bool','sput-b','sput-c','sput-s'][op-0x60]} {cls}.{nm}:{typ}")
        elif op in (0x1A,):
            si = struct.unpack_from('<H', body, i*2+2)[0]
            out.append(f"    @{i:04x} const-string \"{dex.strs[si][:60]}\"")
        elif op in (0x6E,0x6F,0x70,0x71,0x72):
            mi = struct.unpack_from('<H', body, i*2+2)[0]
            mc, mp, mn = dex.methods[mi]
            out.append(f"    @{i:04x} invoke {mc}.{mn} proto{mp}")
        i += w
    return out

def main(path, cls, fname):
    dex = Dex(path)
    want = [i for i,(c,t,n) in enumerate(dex.fields) if c==cls and n==fname]
    if want:
        c,t,n = dex.fields[want[0]]
        print(f"FIELD {c}.{n} declared type = {t}  (field_id {want[0]})")
    cd = dex.class_defs; d = dex.d
    for ci in range(cd):
        base = dex.class_off + 32*ci
        cid = struct.unpack_from('<I', d, base)[0]
        if dex.types[cid] != cls: continue
        coff = struct.unpack_from('<I', d, base+24)[0]
        if coff == 0: print("no class_data"); return
        vals = []
        q = coff
        for _ in range(4): v, q = uleb(d, q); vals.append(v)
        _sf,_if,dm,vm = vals
        print(f"class {cls} class_data: static_f={_sf} inst_f={_if} direct_m={dm} virtual_m={vm}")
        # static + instance fields list (methods come after BOTH)
        q2 = q; idx = 0
        for cnt in (_sf, _if):
            for k in range(cnt):
                di, q2 = uleb(d, q2); idx += di
                acc, q2 = uleb(d, q2)
                f = dex.fields[idx]
                tag = 'static' if cnt == _sf else 'inst'
                if cnt == _sf: print(f"  {tag} field: {f[0]}.{f[2]} : {f[1]}")
        midx = 0
        for kind, cnt in (('direct', dm), ('virtual', vm)):
            idx = 0
            for k in range(cnt):
                di, q = uleb(d, q); midx += di
                acc, q = uleb(d, q)
                co, q = uleb(d, q)
                mc, mp, mn = dex.methods[midx]
                if co == 0: continue
                hits = []
                regs, ins = struct.unpack_from('<HH', d, co)
                n = struct.unpack_from('<I', d, co+12)[0]
                body = d[co+16: co+16+n*2]
                i2 = 0
                while i2 < n:
                    u0 = struct.unpack_from('<H', body, i2*2)[0]
                    op = u0 & 0xFF
                    if op in (0x60,0x62,0x67,0x69):
                        fi = struct.unpack_from('<H', body, i2*2+2)[0]
                        if fi in want:
                            hits.append((hex(op), i2))
                    i2 += W[op]
                if hits or mn == '<clinit>':
                    print(f"── {kind} {mn} (method_id {midx}) hits={hits}")
                    for line in dump_method(dex, co, mn): print(line)

if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2], sys.argv[3])
