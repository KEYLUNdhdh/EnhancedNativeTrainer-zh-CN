"""Export the complete generated change using a temporary Git index.

Includes new source files; leaves the generated checkout's real index untouched.
No binary package is built or installed by this command.
"""
from pathlib import Path
import json
import os
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def export_patch():
    source = ROOT/'build/source'
    ledger = json.loads((ROOT/'localization/context-bindings.json').read_text(encoding='utf-8'))
    with tempfile.TemporaryDirectory(prefix='ent-patch-') as scratch:
        env = dict(os.environ, GIT_INDEX_FILE=str(Path(scratch)/'index'))
        def git(*args):
            return subprocess.check_output(['git','-C',str(source),'-c','core.safecrlf=false',*args],env=env)
        git('read-tree','HEAD')
        # Only the generated inputs belong in this patch, not arbitrary checkout files.
        paths = ['EnhancedNativeTrainer/src/'+p for p in ledger['changed_source_files']]
        paths += ['EnhancedNativeTrainer/EnhancedNativeTrainer.vcxproj',
                  'EnhancedNativeTrainer/EnhancedNativeTrainer.vcxproj.filters']
        # An inherited Debug/ ignore rule also matches tracked src/debug on Windows.
        # Force only the exact generated manifest paths into this temporary index.
        git('add','-f','--',*paths)
        patch = git('diff','--cached','--binary','--full-index','HEAD')
    assert patch
    path = ROOT/'patches/menu-localization.patch'
    path.write_bytes(patch)
    subprocess.run(['git','-C',str(ROOT/'upstream-ent'),'apply','--check',str(path)],check=True)
    return patch


if __name__ == '__main__':
    patch = export_patch()
    print(f'Complete generated-source patch: {len(patch)} bytes; apply --check passed')
