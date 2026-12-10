"""Observe flushed PRE records from a separate process after SEH/termination."""
from pathlib import Path
import hashlib
import json
import subprocess
import uuid
from analyze_rope_trace import analyze

ROOT=Path(__file__).resolve().parents[1]
exe=ROOT/'build/tests/rope_trace_file_test.exe'
output=ROOT/'build'/('rope-trace-flush-'+uuid.uuid4().hex)
results=[]
for mode in ['normal','seh','terminate','error']:
    target=output/mode
    target.mkdir(parents=True)
    run=subprocess.run([str(exe),mode,str(target)],capture_output=True,text=True,timeout=20)
    record={'mode':mode,'exit_code':run.returncode,'stdout':run.stdout.strip()}
    if mode=='error':
        assert run.returncode==0 and 'write_failure_observed=' in run.stdout
    else:
        log=target/'Enhanced Native Trainer/rope-first-shot-trace.log'
        data=log.read_bytes();text=data.decode('utf-8')
        assert 'stage=D07 edge=PRE call=1' in text and 'args=[2,1,2,3]' in text
        assert 'hash=0x2274BC1C4885E333' in text
        assert text.count('edge=POST')==(1 if mode=='normal' else 0)
        assert (run.returncode==0)==(mode=='normal')
        analysis=analyze(text)
        assert not analysis['protocol_issues']
        assert analysis['status']==('all_calls_returned' if mode=='normal' else 'incomplete_call_window')
        if mode!='normal':
            assert analysis['last_unmatched_pre']['stage']=='D07'
        record['analysis_status']=analysis['status']
        record.update(log_path=str(log.relative_to(ROOT)),sha256=hashlib.sha256(data).hexdigest(),contents=text)
    results.append(record)
combined=results[0]['contents']+results[1]['contents']
assert analyze(combined)['last_unmatched_pre']['stage']=='D07'
sources=['features/rope_gun/rope_gun_trace.cpp','features/rope_gun/rope_gun_trace.h','features/rope_gun/rope_gun_trace_file.h',
         'tests/rope_trace_file_test.cpp','scripts/test_rope_trace_flush.ps1','scripts/check_rope_trace_flush.py','scripts/analyze_rope_trace.py']
report={'status':'passed','test':'actual production Windows sink, separate-process readback after abnormal exit',
        'files':{p:hashlib.sha256((ROOT/p).read_bytes()).hexdigest() for p in sources},'results':results}
(ROOT/'build/rope-trace-flush.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
print(json.dumps({'status':'passed','modes':[{k:v for k,v in r.items() if k not in ['contents','sha256','log_path']} for r in results]}))
