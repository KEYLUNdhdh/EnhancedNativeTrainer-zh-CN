"""Record source-only validation, installed-file preservation and open native gates."""
from pathlib import Path
import datetime,hashlib,json,sqlite3,subprocess
from integrate_time_stop import FILES

ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
    before=json.loads((ROOT/'build/time-stop-before.json').read_text(encoding='utf-8'))
    receipts={}
    for name in ('time-stop-test','time-stop-integration','bodyguard-test','rope-test','runtime-test','bodyguard-sdk','bodyguard-reproducibility'):
        p=ROOT/'build'/(name+'.json');r=json.loads(p.read_text(encoding='utf-8-sig'))
        assert r['status']=='passed',name
        receipts[name]={'path':p.relative_to(ROOT).as_posix(),'sha256':sha(p),'result':r.get('result'),
                        'memory_result':r.get('memory_result'),'unknown_version_result':r.get('unknown_version_result'),
                        'units':r.get('units'),'generated_file_count':r.get('generated_file_count')}
    # The production source and its current generated adapter must agree.
    for name in FILES:assert sha(ROOT/'features/time_stop'/name)==sha(ROOT/'build/source/EnhancedNativeTrainer/src/features'/name)
    tested=json.loads((ROOT/'build/time-stop-test.json').read_text(encoding='utf-8-sig'))
    for name,digest in tested['files'].items():assert sha(ROOT/name)==digest,('stale time-stop test',name)
    sdk=json.loads((ROOT/'build/bodyguard-sdk.json').read_text(encoding='utf-8-sig'))
    for name,digest in sdk['files'].items():assert sha(ROOT/name)==digest,('stale SDK check',name)
    repro=json.loads((ROOT/'build/bodyguard-reproducibility.json').read_text(encoding='utf-8'))
    for name,digest in repro['files'].items():assert sha(ROOT/'build/source'/name)==digest,('stale patch replay',name)
    game=Path(before['game_asi']['path']);db=Path(before['game_db']['path'])
    assert sha(game)==before['game_asi']['sha256'],'Installed ASI changed during source work'
    assert sha(db)==before['game_db']['sha256'],'Saved database changed during source work'
    connection=sqlite3.connect(db.as_uri()+'?mode=ro',uri=True)
    row=connection.execute("SELECT FEATURE_ENABLED FROM ENT_FEATURE_ENABLEMENT WHERE FEATURE_NAME='featureRopeGun'").fetchone()
    connection.close();assert row==(0,),row
    owned={
        'features/bodyguard_drive/bodyguard_drive.cpp','localization/context-bindings.json','localization/translation.ini',
        'patches/menu-localization.patch','scripts/check_bodyguard_drive.py','scripts/check_bodyguard_sdk.ps1',
        'scripts/check_localization.py','scripts/check_rope_gun.py','scripts/integrate.py','scripts/integrate_bodyguard_drive.py',
        'scripts/test.ps1','tests/bodyguard_drive_test.cpp','docs/time-stop-port-feasibility.md'}
    baseline={p:d for p,d in before['files'].items() if '__pycache__' not in Path(p).parts and not p.endswith(('.pyc','.pyo'))}
    changed=[p for p,digest in baseline.items() if (ROOT/p).is_file() and sha(ROOT/p)!=digest]
    assert not (set(changed)-owned),('Unexpected pre-existing file change',set(changed)-owned)
    paths=[f'features/time_stop/{n}' for n in FILES]+sorted(owned)+[
        'scripts/check_time_stop.py','scripts/test_time_stop.ps1','scripts/integrate_time_stop.py',
        'scripts/record_time_stop_validation.py','tests/time_stop_test.cpp','tests/time_stop_memory_test.cpp','tests/time_stop_memory_test.rc','docs/time-stop.md',
        'third-party-notices/time-stop-shvdne.txt','validation/time-stop-upstream-materials.json','NOTICE.md']
    archive=ROOT/'build/research/time-stop-20261208/FreezeTime-1.3.zip'
    assert sha(archive)=='6f0a8fc10642c162cdbe5a0b198f09f61774283997369262b89112632d307f58'
    report={
        'status':'source_stage_passed_with_open_native_capability_gates',
        'recorded_at':datetime.datetime.now(datetime.timezone(datetime.timedelta(hours=8))).isoformat(),
        'source_head':subprocess.check_output(['git','rev-parse','HEAD'],cwd=ROOT,text=True).strip(),
        'working_tree_dirty':True,
        'delivery':{'source_and_offline_tests_only':True,'asi_built':False,'packaged':False,'installed':False,'game_started':False,'game_validation':'not_run'},
        'origin':{'project':'GTAJoddy Freeze Time / ZaWarudo 1.3','archive_bytes':archive.stat().st_size,
                  'archive_sha256':sha(archive),'official_source_obtained':False,'port_permission_obtained':False,
                  'strategy':'independent C++ implementation based on published behavior and interface facts; no original code or audio redistribution',
                  'shvdne_reference_commit':'d8e474fb2779f12a0c04282645d561a1d675ec77'},
        'defaults':{'toggle':'J','target':'G','own_vehicle_key':'unassigned','duration_seconds':0,'cooldown_seconds':0,
                    'player_mobile':True,'player_vehicle_exempt':True,'player_thrown_items_exempt':True},
        'verification':receipts,
        'open_gates':[
            'complete projectile enumeration is unavailable in the current SDK and installed SHV exports',
            'projectile fuse, lifetime and explosion timers are not guaranteed to stop',
            'V1.3 ped native flag 292 needs Enhanced population/streaming validation',
            'rotor read requires successful runtime version/probe/signature checks; current disk image has no match',
            'native physics, extreme damage and precise collision impulse fidelity remain untested',
            'original source/audio reuse authorization not obtained; no original binaries/assets redistributed'],
        'game_preservation':{'asi_sha256':sha(game),'asi_unchanged':True,'database_sha256':sha(db),'database_unchanged':True,'featureRopeGun':0},
        'preexisting_changed_files_in_scope':changed,
        'preexisting_other_files_preserved':len(baseline)-len(changed),
        'files':{p:sha(ROOT/p) for p in sorted(set(paths))}}
    target=ROOT/'validation/time-stop-source-validation.json';target.write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n',encoding='utf-8')
    print(json.dumps({k:report[k] for k in ('status','delivery','game_preservation','preexisting_other_files_preserved')},indent=2))
if __name__=='__main__':main()
