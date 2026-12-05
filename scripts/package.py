"""Package a locally verified candidate and its corresponding buildable source."""
from pathlib import Path
import datetime
import hashlib
import json
import struct
import subprocess
import zipfile
import argparse
import re
from export_patch import export_patch

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / 'build/source'


def sha(data):
    return hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--version', required=True, help='Explicit new candidate name; never overwrite an old rc package')
    args = parser.parse_args()
    NAME = args.version
    assert re.fullmatch(r'ENT-58\.0-zh-CN-[a-z0-9-]+',NAME), 'Use a safe ENT-58.0-zh-CN-* version'
    assert not (ROOT/'dist'/(NAME+'.zip')).exists(), 'Choose a new version; existing packages are preserved'
    asi = SOURCE/'EnhancedNativeTrainer/bin/Release/EnhancedNativeTrainer.asi'
    data = asi.read_bytes()
    assert data[:2] == b'MZ'
    pe = struct.unpack_from('<I',data,0x3c)[0]
    assert data[pe:pe+4] == b'PE\0\0'
    machine = struct.unpack_from('<H',data,pe+4)[0]
    flags = struct.unpack_from('<H',data,pe+22)[0]
    assert machine == 0x8664 and flags & 0x2000, 'Expected an x64 DLL/ASI'
    assert b'MenuText.N0007' in data, 'Binary does not contain the new menu keys'
    for path in (SOURCE/'EnhancedNativeTrainer').rglob('*'):
        if path.suffix in ('.cpp','.h','.c','.hpp') and 'tmp' not in path.parts:
            assert path.stat().st_mtime <= asi.stat().st_mtime, 'Source newer than ASI: '+str(path)
    validation = json.loads((ROOT/'build/static-validation.json').read_text(encoding='utf-8'))
    assert validation['status'] == 'passed' and not validation['inherited_token_mismatches']
    runtime = (ROOT/'build/runtime-test.txt').read_text(encoding='utf-8-sig').strip()
    key_count = validation['ini_keys']
    assert f'PASS: production loader, all {key_count} translations' in runtime
    driving = json.loads((ROOT/'build/bodyguard-test.json').read_text(encoding='utf-8-sig'))
    assert driving['status']=='passed'
    for p,h in driving['files'].items():
        assert sha((ROOT/p).read_bytes())==h, 'Driving tests are stale: '+p
    receipt = json.loads((ROOT/'build/runtime-test.json').read_text(encoding='utf-8-sig'))
    assert receipt['status'] == 'passed'
    for p,h in receipt['files'].items():
        assert sha((ROOT/p).read_bytes()) == h, 'Test receipt is stale: '+p
    log = (ROOT/'build/localized-build.log').read_text(encoding='utf-8',errors='replace')
    assert '.vcxproj -> ' in log and ': error ' not in log
    assert ': warning ' not in log
    state_files = list((SOURCE/'EnhancedNativeTrainer/tmp/Release').rglob('*.lastbuildstate'))
    assert len(state_files) == 1, 'Expected one MSBuild toolchain record'
    toolchain = dict(p.split('=',1) for p in state_files[0].read_text(encoding='utf-8-sig').splitlines()[0].split(':') if '=' in p)
    patch = export_patch()
    assert patch
    (ROOT/'patches/menu-localization.patch').write_bytes(patch)
    subprocess.run(['git','-C',str(ROOT/'upstream-ent'),'apply','--check',str(ROOT/'patches/menu-localization.patch')],check=True)
    dist = ROOT/'dist'
    dist.mkdir(exist_ok=True)
    source_zip = dist/(NAME+'-source.zip')
    paths = subprocess.check_output(['git','-C',str(SOURCE),'ls-files','--cached','--others','--exclude-standard','-z']).decode().split('\0')
    # Include all code, project files and import libraries needed for this build.
    # Preview PNGs and authoring spreadsheets are not compiler inputs.
    selected = sorted(set(p for p in paths if p and (p.startswith('EnhancedNativeTrainer/src/')
                or p.startswith('EnhancedNativeTrainer/inc/') or p.startswith('EnhancedNativeTrainer/lib/')
                or p in ('EnhancedNativeTrainer.sln','EnhancedNativeTrainer/main.cpp',
                         'EnhancedNativeTrainer/EnhancedNativeTrainer.vcxproj',
                         'EnhancedNativeTrainer/EnhancedNativeTrainer.vcxproj.filters',
                         'EnhancedNativeTrainer/Documents/ent-config.xml') or p.endswith('.md'))))
    source_hashes = {p:sha((SOURCE/p).read_bytes()) for p in sorted(selected)}
    build_note = '''# Corresponding source for ENT 58.0 zh-CN candidate

This source includes the menu localization changes. Upstream commit:
d1356bcbb96c61ea39e775bd286e51c8adb01ae2 (GPL v2; see source/LICENSE.md).

Includes the driver-seat spawn fix and bodyguard driving. Install BOTH the ASI
and its matching translation.ini. Read docs/bodyguard-driving.md for limitations.
Tour seed coordinates and actual in-car shooting still need in-game validation.

On Windows, install Visual Studio 2022 C++ x64 Build Tools and Windows SDK.
From a Developer PowerShell in the extracted archive, run:

    msbuild source/EnhancedNativeTrainer/EnhancedNativeTrainer.vcxproj /p:Configuration=Release /p:Platform=x64 /p:PlatformToolset=v143 /m:2

Output: source/EnhancedNativeTrainer/bin/Release/EnhancedNativeTrainer.asi
Install it together with translation.ini from the matching runtime archive.
ScriptHookV.dll and an ASI loader are external prerequisites, not included.
The bundled upstream import libraries are linker inputs, not runtime DLLs.
Preview pictures and authoring spreadsheets are omitted; neither is a build input.

The translation recipe, original review and tests are included in localization-project/.
To rerun the recipe there, use scripts/build.ps1; it fetches the pinned upstream
and generates a separate build/source checkout.

Status: compiled and offline-tested; game validation is still pending.
'''
    project_files = [ROOT/'README.md',ROOT/'NOTICE.md',ROOT/'LICENSE.md']
    for folder in ('scripts','tests','features','localization','review-data','docs'):
        project_files += [p for p in (ROOT/folder).rglob('*') if p.is_file() and '__pycache__' not in p.parts
                          and p.suffix in ('.py','.ps1','.cpp','.h','.json','.ini','.tsv','.md')
                          and p.name not in ('existing-source.json','missing-proposals.json')]
    project_files += list(ROOT.glob('ENT_*.md'))
    with zipfile.ZipFile(source_zip,'w',zipfile.ZIP_DEFLATED) as z:
        for p in selected:
            z.write(SOURCE/p,'source/'+p)
        for p in sorted(set(project_files)):
            z.write(p,'localization-project/'+p.relative_to(ROOT).as_posix())
        z.writestr('BUILD.md',build_note)
        z.writestr('source-sha256.json',json.dumps(source_hashes,indent=2)+'\n')
    payloads = {
        'EnhancedNativeTrainer.asi':data,
        'Enhanced Native Trainer/translation.ini':(ROOT/'localization/translation.ini').read_bytes(),
        'INSTALL-zh-CN.md':(ROOT/'docs/安装与实机验收.md').read_bytes(),
        'BODYGUARD-DRIVING-zh-CN.md':(ROOT/'docs/bodyguard-driving.md').read_bytes(),
        'LICENSE.md':(ROOT/'LICENSE.md').read_bytes(),
        'NOTICE.md':(ROOT/'NOTICE.md').read_bytes(),
    }
    manifest = dict(version=NAME,status='candidate_pending_in_game_validation',
                    created_at=datetime.datetime.now(datetime.timezone(datetime.timedelta(hours=8))).isoformat(),
                    upstream_commit='d1356bcbb96c61ea39e775bd286e51c8adb01ae2',
                    review_commit='e0ac25bac85c20451617d94f52815477b52091df',
                    build=dict(configuration='Release',platform='x64',toolset=toolchain['PlatformToolSet'],
                               msvc_tools_version=toolchain['VCToolsVersion'],windows_sdk=toolchain['TargetPlatformVersion'],errors=0,warnings=0),
                    pe=dict(machine='AMD64',dll=True),validation=validation,
                    runtime_test=runtime,bodyguard_test=driving,source_patch_sha256=sha(patch),
                    source_archive=dict(filename=source_zip.name,sha256=sha(source_zip.read_bytes())),
                    source_files=source_hashes,
                    files={p:dict(bytes=len(b),sha256=sha(b)) for p,b in payloads.items()})
    manifest_bytes=(json.dumps(manifest,ensure_ascii=False,indent=2)+'\n').encode('utf-8')
    output=dist/(NAME+'.zip')
    with zipfile.ZipFile(output,'w',zipfile.ZIP_DEFLATED) as z:
        for p,b in payloads.items():z.writestr(p,b)
        z.writestr('manifest.json',manifest_bytes)
    with zipfile.ZipFile(output) as z:
        assert z.testzip() is None
        for p,b in payloads.items():assert z.read(p)==b
    with zipfile.ZipFile(source_zip) as z:
        assert z.testzip() is None
        for p,h in source_hashes.items():assert sha(z.read('source/'+p))==h
    (dist/'manifest.json').write_bytes(manifest_bytes)
    hashes={p.name:sha(p.read_bytes()) for p in (output,source_zip)}
    (dist/'SHA256SUMS.txt').write_text(''.join(h+'  '+n+'\n' for n,h in hashes.items()),encoding='ascii')
    evidence = {k:v for k,v in manifest.items() if k != 'source_files'}
    evidence['archives'] = hashes
    evidence['source_file_count'] = len(source_hashes)
    evidence['game_installation_modified'] = False
    evidence['in_game_test_owner'] = 'user'
    evidence['test_receipt'] = receipt
    (ROOT/'validation').mkdir(exist_ok=True)
    (ROOT/'validation/build-report.json').write_text(json.dumps(evidence,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    print(json.dumps(dict(runtime_package=str(output),source_package=str(source_zip),hashes=hashes,asi_sha256=sha(data)),indent=2))


if __name__ == '__main__':main()
