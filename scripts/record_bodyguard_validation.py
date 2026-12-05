"""Record verified local build/test evidence without packaging or installing."""
from pathlib import Path
import argparse
import datetime
import hashlib
import json
import struct
import subprocess

ROOT = Path(__file__).resolve().parents[1]


def sha(path): return hashlib.sha256(path.read_bytes()).hexdigest()
def read(path): return json.loads((ROOT/path).read_text(encoding='utf-8-sig'))


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source-only',action='store_true',help='Record source tests without claiming a current ASI build')
    args=parser.parse_args()
    static = read('build/static-validation.json')
    loader = read('build/runtime-test.json')
    driving = read('build/bodyguard-test.json')
    repro = read('build/bodyguard-reproducibility.json')
    for receipt in (static,loader,driving,repro): assert receipt['status']=='passed'
    for receipt in (loader,driving):
        for name,expected in receipt['files'].items(): assert sha(ROOT/name)==expected, 'Stale test receipt: '+name
    for name,expected in repro['files'].items(): assert sha(ROOT/'build/source'/name)==expected, 'Stale generated source: '+name
    assert sha(ROOT/'patches/menu-localization.patch')==repro['patch_sha256']
    sdk=read('build/bodyguard-sdk.json')
    assert sdk['status']=='passed' and sdk['source_sha256']==sha(ROOT/'build/source/EnhancedNativeTrainer/src/features/bodyguard_drive.cpp')
    for name,expected in sdk['files'].items(): assert sha(ROOT/name)==expected, 'Stale SDK receipt: '+name
    build=dict(status='not_run',reason='user_requested_no_new_asi',configuration='Release',platform='x64')
    if not args.source_only:
        asi = ROOT/'build/source/EnhancedNativeTrainer/bin/Release/EnhancedNativeTrainer.asi'
        payload = asi.read_bytes()
        pe = struct.unpack_from('<I',payload,0x3c)[0]
        assert payload[:2]==b'MZ' and payload[pe:pe+4]==b'PE\0\0'
        assert struct.unpack_from('<H',payload,pe+4)[0]==0x8664
        assert struct.unpack_from('<H',payload,pe+22)[0]&0x2000
        for path in (ROOT/'build/source/EnhancedNativeTrainer/src').rglob('*'):
            if path.suffix in ('.cpp','.h','.hpp','.c'): assert path.stat().st_mtime<=asi.stat().st_mtime, 'ASI older than '+str(path)
        assert b'BodyguardDrive.Label' in payload and b'[bodyguard-drive]' in payload
        build_log = (ROOT/'build/localized-build.log').read_text(encoding='utf-8',errors='replace')
        assert '.vcxproj -> ' in build_log and ': error ' not in build_log and ': warning ' not in build_log
        state = list((ROOT/'build/source/EnhancedNativeTrainer/tmp/Release').rglob('*.lastbuildstate'))
        assert len(state)==1
        toolchain = dict(p.split('=',1) for p in state[0].read_text(encoding='utf-8-sig').splitlines()[0].split(':') if '=' in p)
        build=dict(status='passed',configuration='Release',platform='x64',toolchain=toolchain,errors=0,warnings=0,
                   asi=str(asi.relative_to(ROOT)).replace('\\','/'),bytes=len(payload),sha256=sha(asi),
                   log_sha256=sha(ROOT/'build/localized-build.log'))
    report = dict(
        feature='ENT vehicle seat exchange with frozen P11 integration', revision_base='dd14989f5da4960240fb57da709e2d619b06ee75', fixed_issues=['vehicle-seat-exchange'], status='offline_verified_in_game_pending',
        recorded_at=datetime.datetime.now(datetime.timezone(datetime.timedelta(hours=8))).isoformat(),
        branch=subprocess.check_output(['git','-C',str(ROOT),'branch','--show-current'],text=True).strip(),
        localization_base='d590d305933c7d68698c5cdb6827193428780919',upstream_commit=repro['upstream_commit'],
        build=build,sdk_syntax_check=sdk,
        static_validation=static,translation_test=loader,bodyguard_controller_test=driving,reproducibility=repro,
        translation_keys=static['ini_keys'],bodyguard_translation_keys=24,seat_translation_keys=3,
        game_validation='not_run',tour_points_in_game_verified=0,tour_points_total=12,
        game_installation_modified=False,release_package_created=False,remote_pushed=False,
        pending=['seat swaps on Enhanced, animations, delayed native effects and best-effort rollback S01-S11', 'P11 masks, obstacle geometry, physical escape, local road candidates and driver property fallback in game', 'P09 attachment versus execution versus visible fire; deferred to game testing', 'P02 native combat perception, including a lone driver and unreturned attacks', 'P05 complex loop detection deferred', 'in-game road reachability for all 12 points','two complete observed tour rounds',
                 'driver and passenger firing compatibility','smooth stopping and continuous leg transitions',
                 'real keyboard/controller/menu behavior','in-game invalidation and both chauffeur conflict orders'])
    path = ROOT/'validation/bodyguard-driving-report.json'
    path.write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    print(json.dumps({k:report[k] for k in ('status','build','translation_keys','game_validation')},ensure_ascii=False,indent=2))


if __name__=='__main__': main()
