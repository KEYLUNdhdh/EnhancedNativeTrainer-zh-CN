"""Verify the real mapped ring after abnormal producer exit, without flushing."""
from pathlib import Path
import hashlib
import json
import mmap
import struct
import subprocess
import uuid
from analyze_rope_trace import analyze,read_ring

ROOT=Path(__file__).resolve().parents[1]
exe=ROOT/'build/tests/rope_trace_file_test.exe'
output=ROOT/'build'/('rope-ring-recovery-'+uuid.uuid4().hex)
results=[]
for mode in ['normal','seh','terminate','live','wrap','disabled','error','benchmark']:
    target=output/mode;target.mkdir(parents=True)
    if mode=='live':
        child=subprocess.Popen([str(exe),mode,str(target)],stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True)
        try:
            assert child.stdout.readline().strip()=='WAITING_NATIVE'
            log=next(target.rglob('rope-native-ring-*.bin'))
            text,ring=read_ring(log)
            assert analyze(text)['last_unmatched_pre']['stage']=='D07'
        finally:
            child.kill()
        stdout,stderr=child.communicate(timeout=15)
        code=child.returncode
    else:
        run=subprocess.run([str(exe),mode,str(target)],capture_output=True,text=True,timeout=30)
        stdout,stderr,code=run.stdout,run.stderr,run.returncode
    record={'mode':mode,'exit_code':code,'stdout':stdout.strip()}
    if mode in ['error','disabled']:
        assert code==0,(mode,stdout,stderr)
        assert not list(target.rglob('*.bin'))
        if mode=='error':assert 'write_failure_observed=' in stdout
    else:
        log=next(target.rglob('rope-native-ring-*.bin'))
        text,ring=read_ring(log);analysis=analyze(text,ring['wrapped'])
        assert analysis['session']==str(ring['session'])
        assert not analysis['protocol_issues'],analysis
        assert not ring['rejected_slots'] and not ring['truncated_records'],ring
        normal=mode in ['normal','benchmark']
        assert (code==0)==normal,(mode,code,stderr)
        assert analysis['status']==('all_calls_returned' if normal else 'incomplete_call_window'),analysis
        if not normal:
            assert analysis['last_unmatched_pre']['stage']=='D07'
            assert 'args=[2,1,2,3]' in analysis['last_unmatched_pre']['raw']
            assert analysis['last_unmatched_pre']['hash']=='0x2274BC1C4885E333'
        if mode in ['wrap','benchmark']:
            assert ring['wrapped'] and ring['valid_records']==ring['capacity']
        record.update(analysis_status=analysis['status'],ring=ring,log_path=log.relative_to(ROOT).as_posix(),sha256=hashlib.sha256(log.read_bytes()).hexdigest())
    results.append(record)

# A torn/corrupted slot must be rejected without inventing a successful POST.
sample=next((output/'normal').rglob('*.bin'))
corrupt=output/'corrupt.bin';corrupt.write_bytes(sample.read_bytes())
with corrupt.open('r+b') as stream,mmap.mmap(stream.fileno(),0) as view:
    offset=4096+2048 # POST of the first pair
    view[offset+16]=view[offset+16]^1
text,ring=read_ring(corrupt)
assert ring['rejected_slots']==[1]
assert analyze(text)['last_unmatched_pre']['stage']=='D07'
with corrupt.open('r+b') as stream,mmap.mmap(stream.fileno(),0) as view:
    struct.pack_into('<Q',view,4096+2048,0) # interrupted writer invalidates a slot first
text,ring=read_ring(corrupt)
assert not ring['rejected_slots'] and analyze(text)['last_unmatched_pre']['stage']=='D07'

sources=['features/rope_gun/rope_gun_trace.cpp','features/rope_gun/rope_gun_trace.h','features/rope_gun/rope_gun_trace_file.h',
 'tests/rope_trace_file_test.cpp','scripts/test_rope_trace_flush.ps1','scripts/check_rope_trace_flush.py','scripts/analyze_rope_trace.py']
report={'status':'passed','test':'actual production file-backed ring, independent-process recovery without per-record flush',
 'files':{p:hashlib.sha256((ROOT/p).read_bytes()).hexdigest() for p in sources},'results':results,
 'corrupt_and_incomplete_slots_rejected':True,'power_loss_durability':'not_claimed','game_validation':'not_run'}
(ROOT/'build/rope-trace-flush.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8',newline='\n')
print(json.dumps({'status':'passed','modes':[{k:v for k,v in r.items() if k in ['mode','exit_code','stdout','analysis_status']} for r in results]}))
