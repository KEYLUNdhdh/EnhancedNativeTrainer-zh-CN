"""Inspect ZaWarudo's CLR metadata/IL without loading or executing the assembly."""
from pathlib import Path
import argparse,hashlib,json,re,sys,zipfile

ROOT=Path(__file__).resolve().parents[1]
def sha(data):return hashlib.sha256(data).hexdigest()
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('archive',type=Path)
    p.add_argument('--dependencies',type=Path,default=ROOT/'build/research/time-stop-20261208/python')
    p.add_argument('--output',type=Path,default=ROOT/'build/research/time-stop-20261210/reference-inventory.json')
    a=p.parse_args();sys.path.insert(0,str(a.dependencies.resolve()))
    import dnfile
    from dncil.cil.body.reader import read_method_body_from_bytes
    from dncil.clr.token import Token
    raw=a.archive.read_bytes()
    with zipfile.ZipFile(a.archive) as z:
        data=z.read('scripts/ZaWarudo.dll')
        entries=[{'name':i.filename,'bytes':i.file_size,'zip_timestamp':list(i.date_time)} for i in z.infolist()]
    pe=dnfile.dnPE(data=data);owners={}
    for t in pe.net.mdtables.TypeDef.rows:
        for m in t.MethodList:owners[id(m.row)]=str(t.TypeName)
    natives={}
    for line in (ROOT/'upstream-ent/EnhancedNativeTrainer/inc/natives.h').read_text().splitlines():
        match=re.search(r'\b(\w+)\([^\n]*?\{\s*(?:return\s+)?invoke<[^>]+>\((0x[0-9A-Fa-f]+)',line)
        if match:natives[int(match[2],16)]=match[1]
    def name(token):
        if token.value>>24==0x70:return 'user-string'
        try:
            row=pe.net.mdtables.tables[token.value>>24].rows[(token.value&0xffffff)-1]
            if token.value>>24==0x2b:
                return str(row.Method.row.Name)
            return str(getattr(row,'Name',getattr(row,'TypeName','?')))
        except (KeyError,IndexError,AttributeError):return f'token:0x{token.value:08x}'
    methods=[]
    for i,m in enumerate(pe.net.mdtables.MethodDef.rows,1):
        item={'token':f'0x{0x06000000+i:08x}','owner':owners.get(id(m)), 'name':str(m.Name),'rva':m.Rva}
        if m.Rva:
            body=read_method_body_from_bytes(pe.get_data(m.Rva));calls=[];hashes=[]
            for ins in body.instructions:
                if ins.opcode.name in ('call','callvirt','newobj') and isinstance(ins.operand,Token):calls.append(name(ins.operand))
                if ins.opcode.name=='ldc.i8':
                    value=ins.operand&0xffffffffffffffff
                    if value in natives:hashes.append({'il_offset':f'0x{ins.offset:04x}','hash':f'0x{value:016x}','sdk_name':natives[value]})
            item.update(il_instruction_count=len(body.instructions),calls=calls,native_hashes=hashes,
                        il_bytes_sha256=sha(pe.get_data(m.Rva,body.size)))
        methods.append(item)
    report={'archive_sha256':sha(raw),'archive_files':entries,'dll_sha256':sha(data),'method_count':len(methods),
            'method_bodies':sum(bool(m.Rva) for m in pe.net.mdtables.MethodDef.rows),
            'mode':'static CLR metadata and IL; assembly not executed; no decompiled source redistributed',
            'methods':methods}
    a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    print(json.dumps({k:report[k] for k in ('archive_sha256','dll_sha256','method_count','method_bodies','mode')},ensure_ascii=False))
if __name__=='__main__':main()
