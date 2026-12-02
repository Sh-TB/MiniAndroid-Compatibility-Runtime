#!/usr/bin/env python3
"""W19: extract the W19 law block from bridge_to_api into its own member
function bridge_to_api_w19 — the 86K-line TU OOM'd the 4GB container
(g++ cc1plus >2.1GB RSS at -O1); the split restores the W18-compilable
single-function size."""
import re

SRC = '/home/z/my-project/miniandroid/src/dex/dalvik_engine.cpp'
HDR = '/home/z/my-project/miniandroid/src/dex/dalvik_engine.h'

lines = open(SRC).read().split('\n')   # 0-based

# 1. locate block: starts at the '═══' line above the W19 comment
start = None
for i, l in enumerate(lines):
    if 'W19 CODER-4 LAW STACK' in l:
        start = i - 1   # the ══ line
        break
assert start is not None, 'start not found'

# 2. end: the F-C4-691 closing — the line '    }' right before the S83 comment
end = None
for i in range(start, len(lines)):
    if 'S83 LOCALE-DEFAULT LAW' in lines[i]:
        # walk back to the last '    }' line
        j = i - 1
        while not lines[j].strip() == '}':
            j -= 1
        end = j   # 0-based index of the closing '}'
        break
assert end is not None, 'end not found'

block = lines[start:end + 1]
print(f'block: lines {start+1}..{end+1} ({len(block)} lines)')

# 3. call-site replacement
call_site = [
    '    // ════════════════════════════════════════════════════════════════',
    '    // W19 CODER-4 LAW STACK (F-C4-664b..F-C4-691) — extracted into',
    '    // bridge_to_api_w19 (W19 build constraint: the 86K-line TU pushed',
    '    // cc1past peak RSS past the 4GB container ceiling at -O1/-O2;',
    '    // the split restores the W18-compilable function size). Semantics',
    '    // unchanged — a pure mechanical extraction.',
    '    if (bridge_to_api_w19(class_name, method, args, result, status))',
    '        return true;',
    '',
]
lines[start:end + 1] = call_site

# 4. build the new function definition, inserted right BEFORE
#    'bool DalvikExecutionEngine::bridge_to_api('
func_head = [
    '// ── W19 CODER-4 LAW STACK (F-C4-664b..F-C4-691) ─────────────────────',
    '// Mechanically extracted from bridge_to_api (same wave, same order):',
    '// the live-census tail (evidence/w18/live_stub_census_after.json: 187',
    '// unique silent stubs, 279 live calls) + the 4APP uncaught roots.',
    '// Semantics: OpenJDK/AOSP only; each law cites its contract + counts.',
    'bool DalvikExecutionEngine::bridge_to_api_w19(',
    '    const std::string& class_name, const std::string& method,',
    '    const std::vector<DalvikValue>& args, DalvikValue& result,',
    '    ApiCallTrace::Status& status) {',
]
func_tail = [
    '    return false;',
    '}',
    '',
]
# de-indent the block body by 4 spaces (it was inside bridge_to_api)
body = []
for l in block:
    if l.startswith('    '):
        body.append(l[4:])
    else:
        body.append(l)

bridge_def = None
for i, l in enumerate(lines):
    if l.startswith('bool DalvikExecutionEngine::bridge_to_api('):
        bridge_def = i
        break
assert bridge_def is not None, 'bridge_to_api def not found'

lines[bridge_def:bridge_def] = func_head + body + func_tail

open(SRC, 'w').write('\n'.join(lines))
print(f'inserted {len(func_head) + len(body) + len(func_tail)} lines before bridge_to_api def (now at {bridge_def + 1})')

# 5. header declaration
hdr = open(HDR).read()
decl = '''    bool bridge_to_api(const std::string& class_name, const std::string& method,
                       const std::vector<DalvikValue>& args, DalvikValue& result,
                       ApiCallTrace::Status& status,
                       uint32_t method_idx_hint = 0xFFFFFFFFu);
'''
new_decl = decl + '''    // ── F-C4-666..691 (W19): the W19 law stack — extracted from
    // bridge_to_api (TU-size build constraint); same dispatch order.
    bool bridge_to_api_w19(const std::string& class_name,
                           const std::string& method,
                           const std::vector<DalvikValue>& args,
                           DalvikValue& result,
                           ApiCallTrace::Status& status);
'''
assert decl in hdr, 'bridge decl not found in header'
hdr = hdr.replace(decl, new_decl, 1)
open(HDR, 'w').write(hdr)
print('header declaration added')
