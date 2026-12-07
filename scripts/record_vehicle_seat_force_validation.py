"""Record forced-seat evidence while preserving the existing teleport V2 work."""
from pathlib import Path
import copy
import datetime
import hashlib
import json
import re
import subprocess

ROOT=Path(__file__).resolve().parents[1]
BEFORE=ROOT/'build/seat-force-before'


def read(path):
    return json.loads(path.read_text(encoding='utf-8-sig'))


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def output(mode):
    result=subprocess.run([str(ROOT/'build/tests/bodyguard_drive_test.exe'),mode],
                          capture_output=True,text=True,check=True)
    text=result.stdout.strip()
    return dict(status='passed',assertions=int(re.search(r'(\d+) assertions',text).group(1)),output=text)


def record():
    before=read(BEFORE/'manifest.json')
    old=read(BEFORE/'validation/bodyguard-driving-report.json')
    report=copy.deepcopy(old)
    receipts={name:read(ROOT/'build'/file) for name,file in {
        'static_validation':'static-validation.json','translation_test':'runtime-test.json',
        'bodyguard_controller_test':'bodyguard-test.json','rope_controller_test':'rope-test.json',
        'sdk_syntax_check':'bodyguard-sdk.json','reproducibility':'bodyguard-reproducibility.json'}.items()}
    for key,receipt in receipts.items():
        assert receipt['status']=='passed',key
        for name,expected in receipt.get('files',{}).items():
            base=ROOT/'build/source' if key=='reproducibility' else ROOT
            assert sha(base/name)==expected,'Stale receipt: '+key+': '+name
    repro=receipts['reproducibility']
    assert sha(ROOT/'patches/menu-localization.patch')==repro['patch_sha256']
    head=subprocess.check_output(['git','-C',str(ROOT),'rev-parse','HEAD'],text=True).strip()
    assert head==before['head'],'Source committed during no-commit delivery'
    subprocess.run(['git','-C',str(ROOT),'diff','--cached','--exit-code'],check=True)

    allowed={
        'features/vehicle_seats/vehicle_seats.cpp','features/vehicle_teleport_gun/vehicle_teleport_gun.cpp',
        'scripts/integrate_vehicle_seats.py','scripts/integrate_bodyguard_drive.py',
        'scripts/check_bodyguard_drive.py','scripts/check_vehicle_teleport_gun.py','scripts/check_rope_gun.py',
        'scripts/test_bodyguard_drive.ps1','scripts/check_bodyguard_sdk.ps1',
        'scripts/record_bodyguard_validation.py','tests/bodyguard_drive_test.cpp',
        'tests/vehicle_teleport_ray_cases.h','tests/vehicle_teleport_gun_cases.h',
        'docs/vehicle-seat-exchange.md','docs/安装与实机验收.md','localization/context-bindings.json'}
    changed=[];protected_sources={}
    for name,expected in before['source'].items():
        actual=sha(ROOT/name)
        if actual!=expected:
            assert name in allowed,'Unexpected source change during forced-seat revision: '+name
            changed.append(name)
        elif name.startswith('features/'):
            protected_sources[name]=actual
    current_source={p.relative_to(ROOT).as_posix() for folder in ('features','scripts','tests','docs','localization')
                    for p in (ROOT/folder).rglob('*') if p.is_file() and '__pycache__' not in p.parts}
    added=sorted(current_source-set(before['source']))
    assert set(added)=={'features/vehicle_seats/vehicle_ride_state.h','tests/vehicle_seat_force_cases.h',
                        'scripts/record_vehicle_seat_force_validation.py'},'Unexpected new source files'

    # The teleport controller may change only its include, type aliases and
    # delegation. The shared resolver's algorithm is checked against the exact
    # pre-revision production body, not a hand-written equivalent.
    prior=(BEFORE/'features/vehicle_teleport_gun/vehicle_teleport_gun.cpp').read_text(encoding='utf-8')
    current=(ROOT/'features/vehicle_teleport_gun/vehicle_teleport_gun.cpp').read_text(encoding='utf-8')
    types=prior[prior.index('enum class RideState {'):prior.index('struct Transaction {')]
    resolver=prior[prior.index('RideContext resolveRide('):prior.index('const char* rideName(')]
    expected=prior.replace('#include "vehicle_seats.h"\n','#include "vehicle_seats.h"\n#include "vehicle_ride_state.h"\n',1)
    expected=expected.replace(types,'using RideState=vehicle_ride::State;\nusing RideContext=vehicle_ride::Context;\n',1)
    expected=expected.replace(resolver,'RideContext resolveRide(Ped p){\n    return vehicle_ride::resolve(p);\n}\n',1)
    assert current==expected,'Teleport business logic changed beyond read-only resolver extraction'
    shared=(ROOT/'features/vehicle_seats/vehicle_ride_state.h').read_text(encoding='utf-8')
    shared_resolver=shared[shared.index('inline Context resolve('):shared.index('inline const char* name(')]
    expected_resolver=resolver.replace('RideContext resolveRide(','inline Context resolve(').replace('RideContext result;','Context result;').replace('RideState::','State::')
    assert shared_resolver==expected_resolver,'Shared tri-state resolver differs from the validated algorithm'
    prior_seats=(BEFORE/'features/vehicle_seats/vehicle_seats.cpp').read_text(encoding='utf-8')
    current_seats=(ROOT/'features/vehicle_seats/vehicle_seats.cpp').read_text(encoding='utf-8')
    for signature in ('bool identity(', 'int actualSeat('):
        def function(text):
            start=text.index(signature)
            return re.sub(r'\s+','',text[start:text.index('\n}',start)+2])
        assert function(prior_seats)==function(current_seats),'Shared identity/occupancy helper changed: '+signature

    changed_generated=sorted(name for name,digest in repro['files'].items()
        if old['reproducibility']['files'].get(name)!=digest)
    expected_generated=['EnhancedNativeTrainer/'+name for name in ('EnhancedNativeTrainer.vcxproj','EnhancedNativeTrainer.vcxproj.filters')]
    expected_generated+=['EnhancedNativeTrainer/src/features/'+name for name in
                         ('vehicle_seats.cpp','vehicle_ride_state.h','vehicle_teleport_gun.cpp')]
    assert changed_generated==sorted(expected_generated),'Generated changes exceeded the authorized controller/shared-resolver scope'

    protected_artifacts=dict(before['protected'])
    inherited_artifact_checks={}
    # The immediate snapshot enumerated dist and the current build. Older ASIs
    # retained under build are also covered by the prior verified checkpoint,
    # copied before this task; never silently accept an unrecorded new binary.
    for name,expected in old['existing_artifacts_preserved']['files'].items():
        normalized=name.replace('\\','/')
        if normalized.endswith('.asi') and normalized not in protected_artifacts:
            protected_artifacts[normalized]=expected;inherited_artifact_checks[normalized]=expected
    for name,expected in protected_artifacts.items():
        path=Path(name) if Path(name).is_absolute() else ROOT/name
        assert sha(path)==expected,'Existing ASI/package/build evidence changed: '+name
    dist={p.relative_to(ROOT).as_posix() for p in (ROOT/'dist').rglob('*') if p.is_file()}
    assert dist=={p for p in protected_artifacts if p.startswith('dist/')},'Package inventory changed'
    before_asi={p for p in protected_artifacts if p.endswith('.asi') and not Path(p).is_absolute()}
    current_asi={p.relative_to(ROOT).as_posix() for folder in ('build','dist') for p in (ROOT/folder).rglob('*.asi')}
    assert current_asi==before_asi,'ASI inventory changed'

    red=read(ROOT/'build/seat-force-red.json')
    assert red['exit_code']==1 and red['production_source_sha256']==before['source']['features/vehicle_seats/vehicle_seats.cpp']
    force=output('seat-force');green=output('force-repro')
    modules={name:output(name) for name in ('geometry','hybrid','driver','v2-integration')}
    for name,result in modules.items():
        assert result['assertions']==old['teleport_v2']['module_tests'][name]['assertions'],'Retained V2 case count changed: '+name
    driving=receipts['bodyguard_controller_test']['result']
    counts=re.search(r'(\d+) assertions \((\d+) P11 regression \+ (\d+) seat \+ (\d+) teleport \+ (\d+) forced seat\)',driving)
    assert counts and tuple(map(int,counts.groups()[1:4]))==(709,146,1587)
    assert int(counts.group(5))==force['assertions'] and 'legacy_total=1915' in driving
    rope_count=int(re.search(r'(\d+) assertions',receipts['rope_controller_test']['result']).group(1))
    assert rope_count==582

    report.update(receipts)
    report.update(feature='Forced seat exchange with unchanged teleport V2 business policy',
        recorded_at=datetime.datetime.now(datetime.timezone(datetime.timedelta(hours=8))).isoformat(),
        status='offline_verified_in_game_pending',revision_base=head,
        delivery='source_only_no_asi_no_packaging_no_install_no_commit_no_push',
        build=dict(status='not_run',reason='user_requested_no_new_asi',configuration='Release',platform='x64'),
        game_validation='not_run',source_committed=False,remote_pushed=False,
        game_started=False,release_package_created=False,game_installation_modified=False,
        game_installation_modified_by_agent=False)
    report['fixed_issues']+=['seat-exchange-forced-vacating','seat-exchange-stale-vehicle-membership','seat-exchange-rollback-sitting-confirmation']
    report['controller_assertions']=dict(bodyguard_and_seat_and_teleport=int(counts.group(1)),
        P11=709,seat_legacy=146,teleport=1587,seat_force=force['assertions'],rope=rope_count,
        total=int(counts.group(1))+rope_count)
    report['seat_force']=dict(
        baseline_regression=red,green_reproduction=green,production_tests=force,
        request_roles=['ordinary_passenger','ENT_bodyguard','unregistered_driver'],
        mechanism=['owned_BlockNonTemporaryEvents_17','CLEAR_PED_TASKS_IMMEDIATELY',
                   'single_TASK_LEAVE_VEHICLE_16_immediate_attempt','cancel_owned_pending_leave_before_insertion',
                   'SET_ENTITY_COORDS_NO_OFFSET_false_false_true_if_still_not_out',
                   'confirm_OnFoot_and_actual_empty_seat_and_no_pending_entry','insert_player','insert_original_NPC','confirm_both_seated'],
        autonomous_leave_completion_required=False,normal_timeout_ms=1000,rollback_timeout_ms=1000,
        third_seat=False,create_delete_damage_Natives=False,unrelated_passengers_modified=False,
        AI_tasks_restored=False,temporary_restriction='restore only this module-owned config flag on the same identity',
        engineering_defaults_not_user_confirmed=dict(outside_model_lateral_margin_m=0.75),
        coverage=['same_frame','full_vehicle','moving_rotated_vehicle','refused_leave','failed_forced_exit',
                  'normal_and_other_stale_raw_vehicle_handles','inconsistent_membership','external_real_vehicle',
                  'delayed_insertion_and_sitting','source_and_target_takeover','pending_third_party_entry',
                  'P11_driver_handoff','P11_passenger_tolerance','preexisting_restriction','identity_loss',
                  'geometry_invalid','independent_deadlines_and_timer_wrap','explicit_rollback_result'],
        shared_ride_resolver=dict(path='features/vehicle_seats/vehicle_ride_state.h',
            exact_validated_body_preserved=True,teleport_business_code_preserved=True,
            identity_and_occupancy_helpers_preserved=True,sha256=sha(ROOT/'features/vehicle_seats/vehicle_ride_state.h')),
        changed_existing_source_paths=sorted(changed),added_source_paths=added,
        changed_generated_files_from_previous_V2=changed_generated,
        protected_feature_files=protected_sources,
        native_research=dict(fixed_sdk_commit=repro['upstream_commit'],sdk='upstream-ent/EnhancedNativeTrainer/inc/natives.h',
            references=['https://raw.githubusercontent.com/citizenfx/natives/master/TASK/ClearPedTasksImmediately.md',
                        'https://raw.githubusercontent.com/citizenfx/natives/master/ENTITY/SetEntityCoordsNoOffset.md',
                        'https://raw.githubusercontent.com/citizenfx/natives/master/PED/SetPedIntoVehicle.md',
                        'https://raw.githubusercontent.com/citizenfx/natives/master/TASK/TaskLeaveVehicle.md',
                        'https://raw.githubusercontent.com/citizenfx/natives/master/PED/SetPedConfigFlag.md']),
        in_game_validation='not_run',limitation='Mocked Native effects cannot prove all Enhanced vehicles, collision safety, or cancellation of arbitrary late engine effects')
    report['teleport_v2']['module_tests']=modules
    report['teleport_v2']['protected_feature_files']={k:v for k,v in protected_sources.items()
        if k.startswith(('features/bodyguard_drive/','features/rope_gun/'))}
    report['teleport_camera_targeting']['protected_production_sections']['ride_state_resolution']=sha(ROOT/'features/vehicle_seats/vehicle_ride_state.h')
    report['teleport_camera_targeting']['ride_state_resolution_extracted_without_logic_change']=True
    baseline=read(BEFORE/'validation/bodyguard-driving-report.json')
    report['previous_V2_validation']=dict(recorded_at=baseline['recorded_at'],controller_assertions=baseline['controller_assertions'],
        status='historical_pre_force_source_checkpoint',sha256=sha(BEFORE/'validation/bodyguard-driving-report.json'))
    report['changed_generated_files_from_baseline']=sorted(set(old['changed_generated_files_from_baseline'])|set(changed_generated))
    report['existing_artifacts_preserved']=dict(status='passed_for_immutable_artifacts',
        file_count=len(protected_artifacts),verified_immutable_file_count=len(protected_artifacts),
        files=protected_artifacts,immediate_snapshot_file_count=len(before['protected']),
        inherited_pre_task_verified_checkpoint_checks=inherited_artifact_checks,agent_wrote_installation=False,
        note='The running game log and runtime-owned INI are not immutable artifacts and were not written by this task')
    if 'installation_runtime_observation' in report:
        report['prior_installation_runtime_observation']=report.pop('installation_runtime_observation')
    report['pending'].insert(0,'Forced seat exchange needs a newly authorized ASI and Enhanced game validation, including moving traffic, special seats and NPC collision/health; AI task restoration is not promised')
    path=ROOT/'validation/bodyguard-driving-report.json'
    path.write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n',encoding='utf-8',newline='\n')
    print(json.dumps(dict(status=report['status'],assertions=report['controller_assertions'],
        protected_artifacts=len(protected_artifacts),generated_files=repro['generated_file_count'],
        teleport_business_unchanged=True,build='not_run',game_validation='not_run'),ensure_ascii=False,indent=2))


if __name__=='__main__':record()
