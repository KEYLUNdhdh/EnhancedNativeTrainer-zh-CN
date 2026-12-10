"""Compile the actual NativeHost class against a deterministic Native boundary."""
from pathlib import Path
import re

ROOT=Path(__file__).resolve().parents[1]
def main():
    runtime=(ROOT/'features/time_stop/time_stop.cpp').read_text(encoding='utf-8')
    host=runtime[runtime.index('class NativeHost : public Host'):runtime.index('NativeHost host;')]
    writer=runtime[runtime.index('void writeTimeStopStatus('):runtime.index('class NativeHost : public Host')]
    test=(ROOT/'tests/time_stop_native_test.cpp').read_text(encoding='utf-8')
    sdk=(ROOT/'upstream-ent/EnhancedNativeTrainer/inc/natives.h').read_text(encoding='utf-8')
    declarations={};namespace=None
    for line in sdk.splitlines():
        match=re.match(r'namespace (\w+)',line)
        if match:namespace=match[1]
        match=re.search(r'NATIVE_DECL\s+(\w+)\s+(\w+)\(([^\n]*)\) \{',line)
        if match:declarations[(namespace,match[2])]=(match[1],match[3])
    unused=[]
    for ns,name in sorted(set(re.findall(r'\b([A-Z]+)::([A-Z_0-9]+)\(',host))):
        assert (ns,name) in declarations,f'Native absent from pinned SDK: {ns}::{name}'
        # Hand-written fakes implement the stateful calls; all other Native
        # boundaries are inert, and are never evidence of game behavior.
        if re.search(r'\b'+name+r'\s*\(',test):continue
        ret,_=declarations[(ns,name)]
        unused.append(f'namespace {ns} {{ template<class... Args> {ret} {name}(Args...) {{ '+('return;' if ret=='void' else 'return {};')+' } }')
    out=ROOT/'build/tests/time-stop';out.mkdir(parents=True,exist_ok=True)
    (out/'time_stop_unused_natives.h').write_text('\n'.join(unused)+'\n',encoding='utf-8')
    (out/'time_stop_native_host.inc').write_text(writer+host,encoding='utf-8')
    print(f'Prepared production NativeHost with {len(unused)} inert Native boundaries')
if __name__=='__main__':main()
