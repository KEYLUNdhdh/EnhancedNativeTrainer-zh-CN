"""Rebuild the recipe and replay the complete patch on an archived clean pin."""
from pathlib import Path
import hashlib
import io
import json
import subprocess
import sys
import tarfile
import uuid
from export_patch import export_patch

ROOT = Path(__file__).resolve().parents[1]
PIN = 'd1356bcbb96c61ea39e775bd286e51c8adb01ae2'


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    ledger = json.loads((ROOT/'localization/context-bindings.json').read_text(encoding='utf-8'))
    paths = ['EnhancedNativeTrainer/src/'+p for p in ledger['changed_source_files']]
    paths += ['EnhancedNativeTrainer/EnhancedNativeTrainer.vcxproj','EnhancedNativeTrainer/EnhancedNativeTrainer.vcxproj.filters']
    source = ROOT/'build/source'
    before = {p:digest(source/p) for p in paths}
    outputs = ['localization/translation.ini','localization/context-bindings.json']
    generated_before = {p:digest(ROOT/p) for p in outputs}
    subprocess.run([sys.executable,str(ROOT/'scripts/integrate.py')],check=True)
    assert before == {p:digest(source/p) for p in paths}, 'Generation is not idempotent'
    assert generated_before == {p:digest(ROOT/p) for p in outputs}
    index_before = subprocess.check_output(['git','-C',str(source),'diff','--cached','--binary'])
    patch = export_patch()
    assert index_before == subprocess.check_output(['git','-C',str(source),'diff','--cached','--binary']), 'Real index changed'
    # Retain this isolated scratch tree for inspection. No repository is reset,
    # cleaned or recursively deleted to perform this verification.
    scratch = ROOT/'build'/('patch-verification-'+uuid.uuid4().hex)
    scratch.mkdir()
    archive = subprocess.check_output(['git','-C',str(ROOT/'upstream-ent'),'-c','core.autocrlf=false','-c','core.eol=lf','archive',PIN,
        'EnhancedNativeTrainer/src','EnhancedNativeTrainer/EnhancedNativeTrainer.vcxproj','EnhancedNativeTrainer/EnhancedNativeTrainer.vcxproj.filters'])
    with tarfile.open(fileobj=io.BytesIO(archive)) as tar:
        for member in tar.getmembers():
            assert (scratch/member.name).resolve().is_relative_to(scratch.resolve())
            assert member.isfile() or member.isdir(), 'Unexpected archive entry'
        tar.extractall(scratch,filter='data')
    subprocess.run(['git','-C',str(scratch),'init','-q'],check=True)
    subprocess.run(['git','-C',str(scratch),'-c','core.autocrlf=false','apply','--check',str(ROOT/'patches/menu-localization.patch')],check=True)
    subprocess.run(['git','-C',str(scratch),'-c','core.autocrlf=false','apply',str(ROOT/'patches/menu-localization.patch')],check=True)
    assert before == {p:digest(scratch/p) for p in paths}, 'Patch replay differs from generated files'
    subprocess.run([sys.executable,str(ROOT/'scripts/integrate.py'),'--output',str(scratch)],check=True)
    assert before == {p:digest(scratch/p) for p in paths}, 'Fresh-pin generation differs from patch replay'
    report = dict(status='passed',upstream_commit=PIN,generated_file_count=len(paths),
        idempotent=True,patch_replay_byte_identical=True,clean_pin_generation_byte_identical=True,
        real_index_preserved=True,patch_sha256=hashlib.sha256(patch).hexdigest(),files=before,
        verification_tree=str(scratch.relative_to(ROOT)))
    (ROOT/'build/bodyguard-reproducibility.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
    print(json.dumps({k:v for k,v in report.items() if k!='files'},indent=2))


if __name__ == '__main__': main()
