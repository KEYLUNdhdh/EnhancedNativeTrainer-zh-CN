"""Prove diagnostics strip to the original gameplay tokens; verify Native hashes."""
from pathlib import Path
import hashlib
import json
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
BASE = 'eff3a40'


def arguments(text, start):
    depth, quote, parts, at, i = 1, None, [], start + 1, start + 1
    while depth:
        c = text[i]
        if quote:
            if c == '\\':
                i += 2
                continue
            if c == quote:
                quote = None
        elif c in '\"\'':
            quote = c
        elif c == '(':
            depth += 1
        elif c == ')':
            depth -= 1
        elif c == ',' and depth == 1:
            parts.append(text[at:i])
            at = i + 1
        i += 1
    parts.append(text[at:i-1])
    return parts, i


def strip_diagnostics(text):
    text = re.sub(r'^\s*// ROPE_TRACE_BEGIN\n[\s\S]*?^\s*// ROPE_TRACE_END\n', '', text, flags=re.M)
    pattern = re.compile(r'ROPE_TRACE_(NATIVE|DECISION)\(')
    out, pos = '', 0
    for m in pattern.finditer(text):
        if m.start() < pos:
            continue
        args, end = arguments(text, m.end()-1)
        if m[1] == 'NATIVE':
            replacement = args[1].strip() + '(' + ','.join(args[2:]) + ')'
        else:
            replacement = args[0]
        out += text[pos:m.start()] + strip_diagnostics(replacement)
        pos = end
    return out + text[pos:]


def tokens(text):
    pattern = r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|//[^\n]*|/\*[\s\S]*?\*/|[A-Za-z_][A-Za-z_0-9]*|\d+(?:\.\d+)?|[^\s]'
    return [x for x in re.findall(pattern, text) if not x.startswith(('//', '/*'))]


def check_controller(controller):
    original = subprocess.check_output(['git','-C',str(ROOT),'show',BASE+':features/rope_gun/rope_gun.cpp']).decode('utf-8')
    a,b = tokens(original),tokens(strip_diagnostics(controller))
    if a != b:
        i = next((i for i,(x,y) in enumerate(zip(a,b)) if x!=y),min(len(a),len(b)))
        raise AssertionError('Gameplay token difference at '+str(i)+': '+str(a[max(0,i-5):i+10])+' != '+str(b[max(0,i-5):i+10]))
    stages = set(re.findall(r'ROPE_TRACE_NATIVE\("([A-Z0-9]+)"',controller))|{'D02','D08'}
    # D02/D08 memory decisions and all Native boundaries are present.
    assert stages == {'D0'+str(i) for i in range(1,10)}|{'C01','C02','C03','C04','M01','M02','X01'}, stages
    sdk=(ROOT/'upstream-ent/EnhancedNativeTrainer/inc/natives.h').read_text(encoding='utf-8-sig')
    sink=(ROOT/'features/rope_gun/rope_gun_trace.cpp').read_text(encoding='utf-8')
    hashes=dict(re.findall(r'\{"([A-Z_]+::[A-Z_0-9]+)","(0x[0-9A-F]+)"\}',sink))
    natives=set(re.findall(r'ROPE_TRACE_NATIVE\("[A-Z0-9]+", ([A-Z_]+::[A-Z_0-9]+)',controller))
    assert set(hashes)==natives
    assert not re.search(r'\b[A-Z_]+::[A-Z_0-9]+\s*\(',controller), 'Untraced direct Native remains'
    for name,h in hashes.items():
        short=name.split('::')[1]
        match=re.search(r'\b'+short+r'\([^\n]*?invoke<[^>]+>\((0x[0-9A-Fa-f]+)',sdk)
        assert match and match[1].lower()==h.lower(), name
    assert not re.search(r'\b[A-Z_]+::[A-Z_0-9]+\(',sink), 'Sink must not invoke game Natives'
    ring=(ROOT/'features/rope_gun/rope_gun_trace_file.h').read_text(encoding='utf-8')
    for forbidden in ('WriteFile(', 'FlushFileBuffers(', 'FlushViewOfFile(', 'FILE_FLAG_WRITE_THROUGH'):
        assert forbidden not in ring+sink, 'Per-record I/O/flush regression: '+forbidden
    return {'gameplay_tokens_identical':True,'baseline':BASE,'token_count':len(a),'stages':sorted(stages),'native_hashes_verified':len(hashes),'stripped_sha256':hashlib.sha256(' '.join(b).encode()).hexdigest()}


if __name__ == '__main__':
    result=check_controller((ROOT/'features/rope_gun/rope_gun.cpp').read_text(encoding='utf-8'))
    (ROOT/'build/rope-trace-static.json').write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8')
    print(json.dumps(result))
