"""Record the V1.3 behavior alignment with fresh source and preservation evidence."""
from pathlib import Path
import argparse,datetime,hashlib,json,sqlite3,subprocess
from integrate_time_stop import FILES

ROOT=Path(__file__).resolve().parents[1]
RESEARCH=ROOT/'build/research/time-stop-20261210'
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def load(path):return json.loads(path.read_text(encoding='utf-8-sig'))
def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--followup',action='store_true');args=parser.parse_args()
    followup=ROOT/'build/research/time-stop-core-followup-20261210'
    before=load((followup if args.followup else RESEARCH)/'installed-before.json')
    for name,digest in before['files'].items():assert sha(Path(name))==digest,('Installed file changed',name)
    db=Path(r'C:/Users/KEYLUN/AppData/Roaming/GTAV Enhanced Native Trainer/ent.db')
    with sqlite3.connect(db.as_uri()+'?mode=ro',uri=True) as conn:
        assert conn.execute("SELECT FEATURE_ENABLED FROM ENT_FEATURE_ENABLEMENT WHERE FEATURE_NAME='featureRopeGun'").fetchone()==(0,)
    receipts={}
    for name in ('time-stop-test','time-stop-integration','bodyguard-test','rope-test','runtime-test','bodyguard-sdk','bodyguard-reproducibility'):
        path=ROOT/'build'/(name+'.json');r=load(path);assert r['status']=='passed',name
        for file,digest in r.get('files',{}).items():
            target=ROOT/'build/source'/file if name=='bodyguard-reproducibility' else ROOT/file
            assert sha(target)==digest,('Stale receipt',name,file)
        receipts[name]={'path':path.relative_to(ROOT).as_posix(),'sha256':sha(path),
                        **{key:r[key] for key in ('result','native_host_result','memory_result','unknown_version_result','units','generated_file_count') if key in r}}
    for name in FILES:assert sha(ROOT/'features/time_stop'/name)==sha(ROOT/'build/source/EnhancedNativeTrainer/src/features'/name)
    inventory=load(RESEARCH/'reference-inventory.json')
    assert inventory['method_count']==101 and inventory['method_bodies']==97
    assert inventory['archive_sha256']=='6f0a8fc10642c162cdbe5a0b198f09f61774283997369262b89112632d307f58'
    (ROOT/'validation/time-stop-v13-reference-inventory.json').write_bytes((RESEARCH/'reference-inventory.json').read_bytes())
    old_path=ROOT/'validation/time-stop-source-validation-rc1.json'
    canonical=ROOT/'validation/time-stop-source-validation.json'
    if not old_path.exists():
        expected=load(ROOT/'dist/ENT-58.0-zh-CN-time-stop-core-rc1/manifest.json')['time_stop_source_checkpoint']['sha256']
        assert sha(canonical)==expected,'Reconcile old source checkpoint before archiving'
        old_path.write_bytes(canonical.read_bytes())
    old=load(old_path)
    paths=[f'features/time_stop/{name}' for name in FILES]+[
        'scripts/test_time_stop.ps1','scripts/check_time_stop.py','scripts/prepare_time_stop_native_test.py',
        'scripts/inspect_time_stop_reference.py','scripts/record_time_stop_alignment.py',
        'scripts/integrate_time_stop.py','tests/time_stop_test.cpp','tests/time_stop_native_test.cpp',
        'tests/time_stop_memory_test.cpp','tests/time_stop_memory_test.rc','docs/time-stop.md','docs/time-stop-v13-alignment.md',
        'patches/menu-localization.patch','validation/time-stop-v13-reference-inventory.json']
    paths+=list(old['files'])
    if args.followup:paths+=['docs/time-stop-v13-core-followup.md','validation/time-stop-projectile-capability.json','README.md']
    report={**old,'status':'source_stage_passed_with_open_native_capability_gates',
            'recorded_at':datetime.datetime.now(datetime.timezone(datetime.timedelta(hours=8))).isoformat(),
            'source_head':subprocess.check_output(['git','rev-parse','HEAD'],cwd=ROOT,text=True).strip(),
            'working_tree_dirty':True,
            'revision':'2026-12-10 V1.3 maintenance and momentum alignment',
            'verification':receipts,
            'delivery':{'source_and_offline_tests_only':True,'asi_built':False,'packaged':False,'installed':False,'game_started':False,'game_validation':'not_run'},
            'reference':{'path':'validation/time-stop-v13-reference-inventory.json','sha256':sha(ROOT/'validation/time-stop-v13-reference-inventory.json'),
                         'archive_sha256':inventory['archive_sha256'],'dll_sha256':inventory['dll_sha256'],'method_count':101,'method_bodies':97,'assembly_executed':False},
            'regression_before':load(RESEARCH/'regression-red.json'),
            'game_preservation':{'all_recorded_files_unchanged':True,'files':before['files'],'featureRopeGun':0,
                                 'installed_binary':'unchanged rc1, not this source revision'},
            'open_gates':[
                'Enhanced in-game reader admission, Native freeze/animation behavior and performance remain untested',
                'ordinary object pool fallback is implemented; complete projectile enumeration is not guaranteed',
                'projectile fuse, lifetime and explosion timers are not guaranteed to pause',
                'exact cumulative collision impulse, extreme damage and population/streaming behavior remain unverified',
                'rotor reader still requires the version/native-probe/unique runtime signature gates',
                'original source/audio port permission not obtained; independently implemented behavior only'],
            'files':{p:sha(ROOT/p) for p in sorted(set(paths))}}
    for key in ('preexisting_changed_files_in_scope','preexisting_other_files_preserved'):
        report.pop(key,None)
    report['historical_rc1_checkpoint']='validation/time-stop-source-validation-rc1.json'
    if args.followup:
        report['revision']='V1.3 core followup: cross-frame admission, projectile lifecycle and entry thaw'
        report['historical_maintenance_regression_before']=report['regression_before']
        report['regression_before']=load(followup/'regression-red.json')
        report['followup_baseline']=load(followup/'source-before.json')
        report['core_followup']={'reader':'cross-frame readback; bounded waits; explicit retry',
            'projectiles':'registered recognized entities; V1.3 timed/distance lock; Native proof and velocity restoration',
            'entry':'pre-seat thaw of vehicle, occupants and trailers; independent of capture budget',
            'full_projectile_pool_implemented':False,'fuse_pause_proven':False}
        report['projectile_capability']=load(ROOT/'validation/time-stop-projectile-capability.json')
        report['open_gates'].append('remaining ENT coexistence, density/settings and feedback requirements are not implemented by this followup')
    encoded=json.dumps(report,ensure_ascii=False,indent=2)+'\n'
    canonical.write_text(encoded,encoding='utf-8')
    target='time-stop-v13-core-followup.json' if args.followup else 'time-stop-v13-alignment.json'
    (ROOT/'validation'/target).write_text(encoded,encoding='utf-8')
    print(json.dumps({'status':report['status'],'native_host':receipts['time-stop-test']['native_host_result'],
                      'game_files_unchanged':True,'featureRopeGun':0,'delivery':report['delivery']},ensure_ascii=False,indent=2))
if __name__=='__main__':main()
