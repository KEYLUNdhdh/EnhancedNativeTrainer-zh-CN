"""Find PRE records without matching POST in the latest diagnostic log session."""
import argparse
import json
from pathlib import Path
import re
import mmap
import struct


def read_ring(path):
    """Read committed, checksum-valid slots, including while the producer runs."""
    records=[];rejected=[]
    with path.open('rb') as source, mmap.mmap(source.fileno(),0,access=mmap.ACCESS_READ) as view:
        if len(view)<64:raise ValueError('Truncated ring header')
        magic,version,header,size,capacity,pid,flags,session,utc,published,reserved=struct.unpack_from('<8s6I4Q',view)
        if magic!=b'ENTRNG2\0' or version!=2 or header!=4096 or size!=2048 or capacity!=8192:
            raise ValueError('Unsupported ring layout')
        if len(view)!=header+size*capacity:raise ValueError('Truncated or oversized ring')
        for index in range(capacity):
            offset=header+index*size
            first=struct.unpack_from('<Q',view,offset)[0]
            if not first:continue
            slot=view[offset:offset+size]
            again=struct.unpack_from('<Q',view,offset)[0]
            sequence,length,digest=struct.unpack_from('<QII',slot)
            if first!=again or sequence!=first or (sequence-1)%capacity!=index:
                rejected.append(index);continue
            if length>size-17:rejected.append(index);continue
            payload=slot[16:16+length];actual=2166136261
            for byte in payload:actual=((actual^byte)*16777619)&0xffffffff
            if digest!=actual:rejected.append(index);continue
            records.append((sequence,payload.decode('utf-8',errors='replace')))
    records.sort()
    latest=records[-1][0] if records else published
    records=[r for r in records if r[0]>latest-capacity]
    return '\n'.join(r[1].rstrip('\r\n') for r in records),{
        'format':'file_backed_ring_v2','pid':pid,'session':session,'created_filetime':utc,
        'capacity':capacity,'slot_bytes':size,'published_sequence':published,'latest_valid_sequence':latest,
        'oldest_valid_sequence':records[0][0] if records else None,'wrapped':latest>capacity,
        'valid_records':len(records),'rejected_slots':rejected,
        'truncated_records':sum('[truncated]' in r[1] for r in records)}


def analyze(text,window_wrapped=False):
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
    pending={};issues=[];evicted=[]
    for row in rows:
        if row.get('edge') not in ['PRE','POST']:
            continue
        key=(row.get('thread'),row.get('call'))
        if row['edge']=='PRE':
            if key in pending:
                issues.append({'line':row['line'],'reason':'duplicate PRE'})
            pending[key]=row
        elif key not in pending:
            if window_wrapped:evicted.append(row)
            else:issues.append({'line':row['line'],'reason':'POST without PRE'})
        elif (row.get('native'),row.get('stage'))!=(pending[key].get('native'),pending[key].get('stage')):
            issues.append({'line':row['line'],'reason':'POST identity mismatch'})
        else:
            del pending[key]
    unmatched=sorted(pending.values(),key=lambda r:r['line'])
    return {'status':'incomplete_call_window' if unmatched else 'all_calls_returned',
            'session':latest[0],'pid':latest[1],'records_in_latest_session':len(rows),
            'last_record':rows[-1],'last_unmatched_pre':unmatched[-1] if unmatched else None,
            'unmatched_pre':unmatched,'protocol_issues':issues,'posts_with_evicted_pre':len(evicted),
            'interpretation':'An unmatched PRE narrows the interrupted call/operation window; it does not alone prove root cause.'}


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('log',type=Path)
    parser.add_argument('--text',type=Path,help='Save decoded chronological text')
    parser.add_argument('--json',type=Path,help='Save analysis JSON')
    args=parser.parse_args()
    path=args.log
    if path.is_dir():
        candidates=[]
        for item in path.glob('rope-native-ring-*.bin'):
            try:
                with item.open('rb') as stream:head=stream.read(64)
                if head[:8]==b'ENTRNG2\0' and len(head)==64:candidates.append((struct.unpack_from('<Q',head,40)[0],item))
            except OSError:continue
        if not candidates:parser.error('No rope-native-ring-*.bin sessions found')
        path=max(candidates,key=lambda item:item[0])[1]
    if path.suffix.lower()=='.bin':
        text,ring=read_ring(path);result=analyze(text,ring['wrapped']);result['ring']=ring
    else:text=path.read_text(encoding='utf-8-sig',errors='replace');result=analyze(text)
    result['source_file']=str(path)
    if args.text:args.text.write_text(text+'\n',encoding='utf-8',newline='\n')
    output=json.dumps(result,ensure_ascii=False,indent=2)
    if args.json:args.json.write_text(output+'\n',encoding='utf-8',newline='\n')
    print(output)
