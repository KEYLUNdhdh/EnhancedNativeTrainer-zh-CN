"""Find PRE records without matching POST in the latest diagnostic log session."""
import argparse
import json
from pathlib import Path
import re


def analyze(text):
    rows=[]
    for number,line in enumerate(text.splitlines(),1):
        if '[rope-trace]' not in line:
            continue
        fields=dict(re.findall(r'\b([A-Za-z_]+)=([^\s]+)',line))
        fields.update(line=number,raw=line)
        rows.append(fields)
    if not rows:
        return {'status':'no_trace_records','unmatched_pre':[]}
    latest=(rows[-1].get('session'),rows[-1].get('pid'))
    rows=[r for r in rows if (r.get('session'),r.get('pid'))==latest]
    pending={};issues=[]
    for row in rows:
        if row.get('edge') not in ['PRE','POST']:
            continue
        key=(row.get('thread'),row.get('call'))
        if row['edge']=='PRE':
            if key in pending:
                issues.append({'line':row['line'],'reason':'duplicate PRE'})
            pending[key]=row
        elif key not in pending:
            issues.append({'line':row['line'],'reason':'POST without PRE'})
        elif (row.get('native'),row.get('stage'))!=(pending[key].get('native'),pending[key].get('stage')):
            issues.append({'line':row['line'],'reason':'POST identity mismatch'})
        else:
            del pending[key]
    unmatched=sorted(pending.values(),key=lambda r:r['line'])
    return {'status':'incomplete_call_window' if unmatched else 'all_calls_returned',
            'session':latest[0],'pid':latest[1],'records_in_latest_session':len(rows),
            'last_record':rows[-1],'last_unmatched_pre':unmatched[-1] if unmatched else None,
            'unmatched_pre':unmatched,'protocol_issues':issues,
            'interpretation':'An unmatched PRE narrows the interrupted call/operation window; it does not alone prove root cause.'}


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('log',type=Path)
    args=parser.parse_args()
    print(json.dumps(analyze(args.log.read_text(encoding='utf-8-sig',errors='replace')),ensure_ascii=False,indent=2))
