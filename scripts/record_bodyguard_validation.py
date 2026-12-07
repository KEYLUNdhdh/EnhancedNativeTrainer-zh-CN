"""Record verified local build/test evidence without packaging or installing."""
from pathlib import Path
import argparse
import datetime
import hashlib
import json
import struct
import subprocess
import re
from integrate_rope_gun import MESSAGES as ROPE_MESSAGES,ACTIONS as ROPE_ACTIONS

ROOT = Path(__file__).resolve().parents[1]


def sha(path): return hashlib.sha256(path.read_bytes()).hexdigest()
def read(path): return json.loads((ROOT/path).read_text(encoding='utf-8-sig'))


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source-only',action='store_true',help='Record source tests without claiming a current ASI build')
    parser.add_argument('--seat-force',action='store_true',help='Record forced seat exchange on the existing uncommitted teleport V2 workspace')
    args=parser.parse_args()
    if args.seat_force:
        if not args.source_only:parser.error('--seat-force requires --source-only; ASI generation is not authorized')
        from record_vehicle_seat_force_validation import record
        record()
        return
    static = read('build/static-validation.json')
    loader = read('build/runtime-test.json')
    driving = read('build/bodyguard-test.json')
    rope = read('build/rope-test.json')
    repro = read('build/bodyguard-reproducibility.json')
    for receipt in (static,loader,driving,rope,repro): assert receipt['status']=='passed'
    for receipt in (loader,driving,rope):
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
        feature='Vehicle teleport gun V2 hybrid OBB picking and driver-first corpse-aware seating', revision_base='8c4e1111c2345ea8192c9866916ad2265b534570', fixed_issues=['vehicle-teleport-gun', 'vehicle-teleport-gun-rollback-sitting-confirmation', 'rope-gun', 'rope-self-query-ownership', 'rope-capacity-endpoint-cancellation', 'rope-actual-seat-input-context', 'vehicle-teleport-camera-ray-targeting', 'vehicle-teleport-ride-state-normalization','vehicle-teleport-hybrid-obb','vehicle-teleport-driver-priority','vehicle-teleport-dead-driver-transaction'], status='offline_verified_in_game_pending',
        initial_implementation_start='eb30b3a', delivery='source_only_no_asi_no_packaging_no_install_no_commit_no_push',
        recorded_at=datetime.datetime.now(datetime.timezone(datetime.timedelta(hours=8))).isoformat(),
        branch=subprocess.check_output(['git','-C',str(ROOT),'branch','--show-current'],text=True).strip(),
        localization_base='d590d305933c7d68698c5cdb6827193428780919',upstream_commit=repro['upstream_commit'],
        build=build,sdk_syntax_check=sdk,
        static_validation=static,translation_test=loader,bodyguard_controller_test=driving,rope_controller_test=rope,reproducibility=repro,
        translation_keys=static['ini_keys'],bodyguard_translation_keys=24,seat_translation_keys=3,teleport_gun_translation_keys=4,rope_translation_keys=len(ROPE_MESSAGES),rope_hotkey_translation_keys=len(ROPE_ACTIONS),
        teleport_gun_policy=dict(missions_allowed=True,same_vehicle='no_op',normal_timeout_ms=1000,rollback_timeout_ms=1000,restored_conflict_winner='teleport_gun'),
        rollback_player_confirmation=dict(required=['original_vehicle', 'original_seat_occupancy', 'IS_PED_SITTING_IN_VEHICLE', 'confirmed_ride_state'],
            pending_ownership='retain_original_transaction_and_existing_P11_tolerance', timeout_ms=1000,
            production_test='tests/vehicle_teleport_gun_cases.h::gunRollbackSittingTests',
            coverage=['immediate_and_delayed_restore_with_and_without_displaced_NPC', 'wait_at_999ms_and_confirm_before_deadline',
                      'sitting_in_target_does_not_confirm_original_vehicle', 'timeout_at_1000ms_across_timer_wrap',
                      'no_duplicate_restore_or_deadline_reset', 'source_seat_taken_preserves_original_conflict_exit',
                      'P11_invalidation_and_external_moves_remain_effective']),
        game_validation='not_run',tour_points_in_game_verified=0,tour_points_total=12,
        game_installation_modified=False,release_package_created=False,game_started=False,source_committed=False,remote_pushed=False,
        pending=['teleport normalized ride states and raw membership/sitting/entry flags need a newly authorized ASI and real-game validation; the cause of raw handle 1026 is unknown', 'rope native attach physics, static anchor collision compatibility, hanging and towing in Enhanced', 'rope force calibration, keyboard/controller rebindings, 20/64 performance and story scripts', 'rope unbreakable applies to new ropes only; shared textures intentionally remain resident', 'teleport gun camera rays, 2000m request versus actual engine collision/streaming range, in-car viewpoints and physical input', 'teleport gun story-script compatibility during missions; no mission-flag restriction', 'teleport gun special vehicles, moving vehicles, delayed seat effects and recovery G01-G11', 'seat swaps on Enhanced, animations, delayed native effects and best-effort rollback S01-S11', 'P11 masks, obstacle geometry, physical escape, local road candidates and driver property fallback in game', 'P09 attachment versus execution versus visible fire; deferred to game testing', 'P02 native combat perception, including a lone driver and unreturned attacks', 'P05 complex loop detection deferred', 'in-game road reachability for all 12 points','two complete observed tour rounds',
                 'driver and passenger firing compatibility','smooth stopping and continuous leg transitions',
                 'real keyboard/controller/menu behavior','in-game invalidation and both chauffeur conflict orders'])
    baseline_report = json.loads(subprocess.check_output(['git','-C',str(ROOT),'show',report['revision_base']+':validation/bodyguard-driving-report.json']))
    changed_generated = sorted(name for name, digest in repro['files'].items()
        if baseline_report['reproducibility']['files'].get(name) != digest)
    report['changed_generated_files_from_baseline'] = changed_generated
    expected_generated=['EnhancedNativeTrainer/'+name for name in ('EnhancedNativeTrainer.vcxproj','EnhancedNativeTrainer.vcxproj.filters')]
    expected_generated+=['EnhancedNativeTrainer/src/features/'+name for name in ('bodyguards.cpp','vehicle_teleport_gun.cpp','vehicle_teleport_geometry.h','vehicle_teleport_targeting.cpp','vehicle_teleport_targeting.h','vehicle_teleport_seat_policy.cpp','vehicle_teleport_seat_policy.h')]
    assert changed_generated == sorted(expected_generated), 'V2 revision exceeded its generated-source scope'
    red = (read('build/teleport-v2-red.json') if (ROOT/'build/teleport-v2-red.json').is_file()
           else read('validation/bodyguard-driving-report.json')['teleport_v2']['baseline_regression'])
    assert red['baseline'] == report['revision_base']
    baseline_source = subprocess.check_output(['git','-C',str(ROOT),'show',report['revision_base']+':features/vehicle_teleport_gun/vehicle_teleport_gun.cpp'])
    assert red['source_sha256'] == hashlib.sha256(baseline_source).hexdigest(), 'Red tests did not use the requested baseline controller'
    assert len(red['runs'])==2 and all(run['exit_code']==1 for run in red['runs'])
    report['rope_logic_revision']=baseline_report['rope_logic_revision']
    report['teleport_camera_targeting']=dict(baseline_regression=baseline_report['teleport_camera_targeting']['baseline_regression'],ray_range_m=2000,query_timeout_ms=2000,
        trace_flags=511,option_flags=0,ignored_entity='press_time_player',snapshot=['camera_origin','camera_direction','player_identity','source_vehicle_identity','actual_source_seat'],
        query_budget=1,native_probes_per_request_max=2,release_handle='only_on_native_status_0_or_2',pending_outputs='never_read',
        query_reserves_seats=False,transaction_and_rollback_timeout_ms=1000,rope_ray_range_m=500,
        production_tests='tests/vehicle_teleport_ray_cases.h::gunRayAllTests',
        diagnostics=['input_edges_and_release_gate','camera_snapshot','ray_status_changes','hit_entity','vehicle_resolution','rejection_and_cancellation_reasons'],
        game_validation='not_run')
    baseline_code=baseline_source.decode('utf-8').replace('\r\n','\n')
    current_code=(ROOT/'features/vehicle_teleport_gun/vehicle_teleport_gun.cpp').read_text(encoding='utf-8')
    unchanged_sections={}
    for name,start,end in [('ride_state_resolution','RideContext resolveRide(', 'void rayEvent('),
                           ('P11_transient_association','bool associated()', 'void event('),
                           ('camera_ray_geometry','    aimQuery.started=now();aimQuery.origin=CAMERA::GET_GAMEPLAY_CAM_COORD();','    std::ostringstream out;'),
                           ('shooting_suppression','bool vehicle_teleport_gun_suppresses_fire()','void update_vehicle_teleport_gun()')]:
        old=baseline_code[baseline_code.index(start):baseline_code.index(end,baseline_code.index(start))]
        new=current_code[current_code.index(start):current_code.index(end,current_code.index(start))]
        assert old==new, 'Protected teleport section changed: '+name
        unchanged_sections[name]=hashlib.sha256(new.encode('utf-8')).hexdigest()
    report['teleport_camera_targeting']['protected_production_sections']=unchanged_sections
    old_input=baseline_code[baseline_code.index('void update_vehicle_teleport_gun()'):]
    new_input=current_code[current_code.index('void update_vehicle_teleport_gun()'):]
    assert old_input==new_input, 'Input/release gate changed outside V2 scope'
    unchanged_sections['input_and_release_gate']=hashlib.sha256(new_input.encode('utf-8')).hexdigest()
    report['teleport_ride_state']=baseline_report['teleport_ride_state']
    report['teleport_ride_state']['baseline_user_report']='normal teleport works; raw Native flags and original 1026 cause not independently remeasured'
    for constant in ('constexpr Tick Limit=1000;','constexpr Tick QueryLimit=2000;','constexpr float RayRange=2000.0f;','constexpr int RayFlags=511;'):
        assert constant in current_code and constant in baseline_code
    mode_results={}
    for mode in ('geometry','hybrid','driver','v2-integration'):
        output=subprocess.run([str(ROOT/'build/tests/bodyguard_drive_test.exe'),mode],capture_output=True,text=True,check=True).stdout.strip()
        mode_results[mode]=dict(status='passed',assertions=int(re.search(r'(\d+) assertions',output).group(1)),output=output)
    assert 'legacy_total=1915' in driving['result'], 'Legacy controller cases were not preserved'
    assert subprocess.check_output(['git','-C',str(ROOT),'rev-parse','HEAD'],text=True).strip()==report['revision_base'], 'Unexpected source commit during no-commit delivery'
    subprocess.run(['git','-C',str(ROOT),'diff','--cached','--exit-code'],check=True)
    protected_features={}
    for folder in ('features/bodyguard_drive','features/vehicle_seats','features/rope_gun'):
        names=subprocess.check_output(['git','-C',str(ROOT),'ls-tree','-r','--name-only',report['revision_base'],'--',folder],text=True).splitlines()
        for name in names:
            expected=subprocess.check_output(['git','-C',str(ROOT),'show',report['revision_base']+':'+name])
            assert (ROOT/name).read_bytes().replace(b'\r\n',b'\n')==expected.replace(b'\r\n',b'\n'), 'Protected feature changed: '+name
            protected_features[name]=sha(ROOT/name)
    report['teleport_gun_policy']['seat_priority']=['free_driver','dead_driver_after_confirmed_vacating','free_passenger','ordinary_NPC_passenger_when_full','ENT_bodyguard_passenger_when_full','reject']
    report['teleport_v2']=dict(
        baseline_regression=red,baseline_functional_commit='50db9938981c7e44456d3071481cf22b1c15f874',
        baseline_in_game_status='user_reports_normal_teleport; not_retested_by_agent',legacy_controller_assertions=1915,legacy_with_rope_assertions=2497,
        module_tests=mode_results,new_assertions=sum(result['assertions'] for result in mode_results.values()),
        independent_module_A_checkpoint=read('build/teleport-v2-module-a.json'),
        dead_driver_red_checkpoint=read('build/teleport-v2-dead-red.json'),
        module_A=dict(method='native_then_request_only_linear_Ray_OBB_slabs',ray_range_m=2000,deadline_ms=2000,
            single_engine_handle=True,max_native_probes=2,verification_uses_original_deadline=True,
            native_valid_vehicle_always_wins=True,no_retarget_on_seat_failure=True,pool_api='worldGetAllVehicles',
            pool_initial_capacity=128,pool_max_capacity=4096,pool_full_at_max='reject_as_possibly_truncated',model_cache_capacity=256,
            cached='model_local_bounds_only',poses='fresh_for_every_request_and_commit_revalidation',
            broad_phase='origin_enclosing_sphere_with_Gram_matrix_norm_bound; conservative_for_off_centre_large_models',
            selected='smallest_entry_depth_then_handle; reject_closest_if_occluded_or_not_targetable',
            occlusion='full_box_exit_plus_0.1m_before_known_blocker; current_source_and_loaded_wrecks_can_veto',
            precommit='single_verification_ray_and_fresh_geometries_of_original_complete_pool; never_reselect',
            diagnostics=['detection_method','pool_count','pool_truncated','broad_phase_candidates','obb_tests','obb_hits',
                         'blocker_depth','selected_entry_depth','selected_vehicle','scan_elapsed_ms','verification_elapsed_ms','rejection_reason']),
        module_B=dict(priority=report['teleport_gun_policy']['seat_priority'],corpse_death_native='IS_ENTITY_DEAD_FALSE',
            stage='VacatingDeadDriver',operation='one_TASK_LEAVE_VEHICLE_flag_16',coordinate_move=False,delete_or_revive=False,
            driver_entry_requires=['corpse_identity_and_death_preserved','actual_driver_seat_free','no_pending_seat_entry','corpse_on_foot','finite_exit_position_outside_vehicle_box'],
            dead_driver_wait_ms=250,normal_timeout_ms=1000,rollback_timeout_ms=1000,
            fallback='passenger_only_after_observable_owned_leave_terminal_and_no_active_other_task; no_timer_reset',
            corpse_rollback='never_reseat_or_revive',ENT_dead_cleanup='defer_while_seat_reserved; preserve_config_after_completion',
            native_corpse_behavior='not_verified_in_Enhanced'),
        engineering_defaults_not_user_confirmed=dict(pool_initial=128,pool_max=4096,model_cache=256,pose_tolerance=0.002,blocker_gap_m=0.1,corpse_box_clearance_m=0.1,corpse_wait_ms=250),
        protected_feature_files=protected_features,head_unchanged=True,index_unstaged=True,game_validation='not_run',in_game_performance='not_measured')
    report['pending']=['V2 loaded-vehicle picking and occlusion at 30/50/100/200/500m; OBB is not the collision mesh',
                       'V2 corpse warp-out support, bus front seats, exit safety and pending task behaviour in Enhanced',
                       'V2 pool size, cache churn, scan/verification frame time and story scripts']+report['pending']
    counts={name:int(re.search(r'(\d+) assertions',receipt['result']).group(1)) for name,receipt in [('existing',driving),('rope',rope)]}
    assert counts['existing']==1915+report['teleport_v2']['new_assertions']
    assert counts['rope']==baseline_report['controller_assertions']['rope']
    report['controller_assertions']={**counts,'total':sum(counts.values())}
    report['rope_stages']={name:'offline_verified_in_game_pending' for name in ['surface_endpoints_and_native_resources','multi_rope_controls_and_rebindable_input','enhanced_pull_and_lifecycle']}
    report['rope_gun_policy'] = dict(default_mode='enhanced', unbreakable_new_ropes=True, capacity_default=20,capacity_max=64,
        length_min_m=0.25,length_max_m=200,ray_range_m=500,point_tolerance_m=0.25,selection_tolerance_m=0.4,
        resource_timeout_ms=2000,rope_type=4,default_strength=3,default_speed_m_s=15,dt_cap_s=0.05,
        spring_k=4800,damping_c=720,per_rope_cap=36000,per_entity_cap=72000,force_type=2,mass_scaling=False,
        velocity_model='entity_linear_velocity_approximation',shared_textures='never_unload_without_global_ownership_proof',
        force_calibration='not_run',endpoints_persisted=False,game_validation='not_run')
    protected = ROOT/'build/teleport-v2-protected-before.json'
    if args.source_only and protected.is_file():
        prior = json.loads(protected.read_text(encoding='utf-8'))
        runtime_changes=[];immutable_count=0
        for name, expected in prior.items():
            path=Path(name) if Path(name).is_absolute() else ROOT/name
            actual=sha(path)
            # A running ENT registers missing keys and rewrites its own INI.
            # Observe this external mutable file; never overwrite it or allow
            # its drift to hide any ASI/package/project-file change.
            mutable_external_ini=Path(name).is_absolute() and Path(name).name.lower()=='translation.ini'
            if mutable_external_ini:
                if actual!=expected:runtime_changes.append(dict(path=name,baseline_sha256=expected,observed_sha256=actual))
            else:
                immutable_count+=1
                assert actual==expected, 'Protected existing artifact changed: '+name
        current_asi = {str(p.relative_to(ROOT)) for folder in ('build','dist') for p in (ROOT/folder).rglob('*.asi')}
        assert current_asi == {p for p in prior if p.endswith('.asi') and not Path(p).is_absolute()}, 'ASI inventory changed'
        current_dist = {str(p.relative_to(ROOT)) for p in (ROOT/'dist').rglob('*') if p.is_file()}
        assert current_dist == {p for p in prior if p.startswith('dist\\') or p.startswith('dist/')}, 'Package inventory changed'
        report['existing_artifacts_preserved'] = dict(status='passed_for_immutable_artifacts',file_count=len(prior),
            verified_immutable_file_count=immutable_count,files=prior,observed_external_runtime_changes=runtime_changes,
            agent_wrote_installation=False,installation_hashes_match_baseline=not runtime_changes)
        observation=ROOT/'build/teleport-v2-installation-observation.json'
        if observation.is_file():report['installation_runtime_observation']=json.loads(observation.read_text(encoding='utf-8'))
        report['game_installation_modified_by_agent']=False
    path = ROOT/'validation/bodyguard-driving-report.json'
    path.write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n',encoding='utf-8',newline='\n')
    print(json.dumps({k:report[k] for k in ('status','build','translation_keys','game_validation')},ensure_ascii=False,indent=2))


if __name__=='__main__': main()
