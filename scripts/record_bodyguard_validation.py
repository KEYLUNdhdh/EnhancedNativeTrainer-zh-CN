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
    args=parser.parse_args()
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
        feature='Vehicle teleport gun normalized ride state with protected ray, rope and P11 policies', revision_base='aa769f1f4d2f1d5bb8e454a01afceb39f3786392', fixed_issues=['vehicle-teleport-gun', 'vehicle-teleport-gun-rollback-sitting-confirmation', 'rope-gun', 'rope-self-query-ownership', 'rope-capacity-endpoint-cancellation', 'rope-actual-seat-input-context', 'vehicle-teleport-camera-ray-targeting', 'vehicle-teleport-ride-state-normalization'], status='offline_verified_in_game_pending',
        initial_implementation_start='eb30b3a', delivery='source_only_no_asi_no_packaging_no_install',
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
        game_installation_modified=False,release_package_created=False,remote_pushed=False,
        pending=['teleport normalized ride states and raw membership/sitting/entry flags need a newly authorized ASI and real-game validation; the cause of raw handle 1026 is unknown', 'rope native attach physics, static anchor collision compatibility, hanging and towing in Enhanced', 'rope force calibration, keyboard/controller rebindings, 20/64 performance and story scripts', 'rope unbreakable applies to new ropes only; shared textures intentionally remain resident', 'teleport gun camera rays, 2000m request versus actual engine collision/streaming range, in-car viewpoints and physical input', 'teleport gun story-script compatibility during missions; no mission-flag restriction', 'teleport gun special vehicles, moving vehicles, delayed seat effects and recovery G01-G11', 'seat swaps on Enhanced, animations, delayed native effects and best-effort rollback S01-S11', 'P11 masks, obstacle geometry, physical escape, local road candidates and driver property fallback in game', 'P09 attachment versus execution versus visible fire; deferred to game testing', 'P02 native combat perception, including a lone driver and unreturned attacks', 'P05 complex loop detection deferred', 'in-game road reachability for all 12 points','two complete observed tour rounds',
                 'driver and passenger firing compatibility','smooth stopping and continuous leg transitions',
                 'real keyboard/controller/menu behavior','in-game invalidation and both chauffeur conflict orders'])
    baseline_report = json.loads(subprocess.check_output(['git','-C',str(ROOT),'show',report['revision_base']+':validation/bodyguard-driving-report.json']))
    changed_generated = sorted(name for name, digest in repro['files'].items()
        if baseline_report['reproducibility']['files'].get(name) != digest)
    report['changed_generated_files_from_baseline'] = changed_generated
    assert changed_generated == ['EnhancedNativeTrainer/src/features/vehicle_teleport_gun.cpp'], 'Ride-state revision exceeded its generated-source scope'
    red = (read('build/teleport-occupancy-red.json') if (ROOT/'build/teleport-occupancy-red.json').is_file()
           else read('validation/bodyguard-driving-report.json')['teleport_ride_state']['baseline_regression'])
    assert red['baseline'] == report['revision_base']
    baseline_source = subprocess.check_output(['git','-C',str(ROOT),'show',report['revision_base']+':features/vehicle_teleport_gun/vehicle_teleport_gun.cpp'])
    assert red['source_sha256'] == hashlib.sha256(baseline_source).hexdigest(), 'Red tests did not use the requested baseline controller'
    assert len(red['runs'])==3 and all(run['exit_code']==1 for run in red['runs'])
    report['rope_logic_revision']=baseline_report['rope_logic_revision']
    report['teleport_camera_targeting']=dict(baseline_regression=baseline_report['teleport_camera_targeting']['baseline_regression'],ray_range_m=2000,query_timeout_ms=2000,
        trace_flags=511,option_flags=0,ignored_entity='press_time_player',snapshot=['camera_origin','camera_direction','player_identity','source_vehicle_identity','actual_source_seat'],
        query_budget=1,release_handle='only_on_native_status_0_or_2',pending_outputs='never_read',
        query_reserves_seats=False,transaction_and_rollback_timeout_ms=1000,rope_ray_range_m=500,
        production_tests='tests/vehicle_teleport_ray_cases.h::gunRayAllTests',
        diagnostics=['input_edges_and_release_gate','camera_snapshot','ray_status_changes','hit_entity','vehicle_resolution','rejection_and_cancellation_reasons'],
        game_validation='not_run')
    baseline_code=baseline_source.decode('utf-8').replace('\r\n','\n')
    current_code=(ROOT/'features/vehicle_teleport_gun/vehicle_teleport_gun.cpp').read_text(encoding='utf-8')
    unchanged_sections={}
    for name,start,end in [('seat_priority','    int count=VEHICLE::GET_VEHICLE_MODEL_NUMBER_OF_SEATS(ENTITY::GET_ENTITY_MODEL(target));','    if(bodyguard_drive_owns_vehicle(target))'),
                           ('ray_and_transaction_limits','using Tick=std::uint32_t;','enum class Stage'),
                           ('camera_ray_geometry','    aimQuery.started=now();aimQuery.origin=CAMERA::GET_GAMEPLAY_CAM_COORD();','    std::ostringstream out;'),
                           ('seat_reservations','bool vehicle_teleport_gun_busy()','void cancel_vehicle_teleport_gun('),
                           ('shooting_suppression','bool vehicle_teleport_gun_suppresses_fire()','void update_vehicle_teleport_gun()')]:
        old=baseline_code[baseline_code.index(start):baseline_code.index(end,baseline_code.index(start))]
        new=current_code[current_code.index(start):current_code.index(end,current_code.index(start))]
        assert old==new, 'Protected teleport section changed: '+name
        unchanged_sections[name]=hashlib.sha256(new.encode('utf-8')).hexdigest()
    report['teleport_camera_targeting']['protected_production_sections']=unchanged_sections
    report['teleport_ride_state']=dict(
        functional_base='f151f61b2eb2545837629bb819522ec59e6afa5b',baseline_regression=red,
        incident_evidence=dict(source='read_only_game_log_and_user_on_foot_confirmation',
            observed_at='2026-12-06T23:35:53+08:00',log_sha256='fa4dcf4cd550f6280799f8dbf8a52010f83c8ce6068696f7b87b760cbb223da8',
            matching_lines=341,rays_completed=40,vehicles_resolved=29,source_not_seated=19,same_vehicle=10,transactions_started=0,
            raw_vehicle=1026,actual_seat=-2,native_membership_flags='not_recorded_in_that_binary',root_cause_of_raw_handle='unknown'),
        states=['on-foot','seated','transition-or-inconsistent'],
        on_foot='all_membership_sitting_and_entry_flags_false_and_no_observed_seat; normalize_vehicle_to_zero_even_with_stale_raw_handle',
        seated='both_membership_flags_true_specific_vehicle_sitting_true_actual_seat_present_and_not_getting_in',
        unsettled='reject_new_requests_and_cancel_pending_queries; never_treat_missing_seat_alone_as_on_foot',
        native_evidence=['GET_VEHICLE_PED_IS_IN_FALSE','IS_PED_IN_ANY_VEHICLE_FALSE','IS_PED_SITTING_IN_ANY_VEHICLE',
                         'IS_PED_GETTING_INTO_A_VEHICLE','GET_PED_IN_VEHICLE_SEAT','IS_PED_SITTING_IN_VEHICLE'],
        integration=['input_aliases_and_release_reset','press_time_snapshot','pending_query_context','source_request_validation',
                     'transaction_source_and_target_checks','rollback_confirmation','NPC_exit_and_recovery','target_occupant_resolution'],
        p11_tolerance='existing_transaction_only_with_authoritative_source_or_owned_target_occupancy; original_zero_getter_source_exception_retained',
        rollback_timeout_ms=1000,diagnostics=['raw_vehicle','actual_seat','in_any_vehicle','sitting_in_any_vehicle',
            'getting_into_vehicle','sitting_in_vehicle','ride_state','resolved_vehicle','resolved_seat','npc_prefixed_fields'],
        production_tests='tests/vehicle_teleport_occupancy_cases.h::gunOccupancyAllTests',
        coverage=['walking_with_stale_handle_to_other_and_old_vehicle','both_on_foot_aliases_and_delayed_move',
                  'raw_handle_drift_during_walking_query','confirmed_driver_and_passenger_seats_and_same_vehicle_noop',
                  '11_unsettled_state_combinations_and_release_before_retry','transition_during_pending_query_and_no_revival',
                  'NPC_stale_handle_immediate_delayed_exit_and_restore','NPC_entering_or_moving_to_another_vehicle',
                  'on_foot_target_ped_with_stale_handle_rejected','P11_rollback_membership_lag_and_999_1000ms_deadline'],
        game_validation='not_run')
    counts={name:int(re.search(r'(\d+) assertions',receipt['result']).group(1)) for name,receipt in [('existing',driving),('rope',rope)]}
    report['controller_assertions']={**counts,'total':sum(counts.values())}
    report['rope_stages']={name:'offline_verified_in_game_pending' for name in ['surface_endpoints_and_native_resources','multi_rope_controls_and_rebindable_input','enhanced_pull_and_lifecycle']}
    report['rope_gun_policy'] = dict(default_mode='enhanced', unbreakable_new_ropes=True, capacity_default=20,capacity_max=64,
        length_min_m=0.25,length_max_m=200,ray_range_m=500,point_tolerance_m=0.25,selection_tolerance_m=0.4,
        resource_timeout_ms=2000,rope_type=4,default_strength=3,default_speed_m_s=15,dt_cap_s=0.05,
        spring_k=4800,damping_c=720,per_rope_cap=36000,per_entity_cap=72000,force_type=2,mass_scaling=False,
        velocity_model='entity_linear_velocity_approximation',shared_textures='never_unload_without_global_ownership_proof',
        force_calibration='not_run',endpoints_persisted=False,game_validation='not_run')
    protected = ROOT/'build/teleport-occupancy-protected-before.json'
    if args.source_only and protected.is_file():
        prior = json.loads(protected.read_text(encoding='utf-8'))
        for name, expected in prior.items():
            assert sha(ROOT/name) == expected, 'Protected existing artifact changed: '+name
        current_asi = {str(p.relative_to(ROOT)) for folder in ('build','dist') for p in (ROOT/folder).rglob('*.asi')}
        assert current_asi == {p for p in prior if p.endswith('.asi') and not Path(p).is_absolute()}, 'ASI inventory changed'
        current_dist = {str(p.relative_to(ROOT)) for p in (ROOT/'dist').rglob('*') if p.is_file()}
        assert current_dist == {p for p in prior if p.startswith('dist\\') or p.startswith('dist/')}, 'Package inventory changed'
        report['existing_artifacts_preserved'] = dict(status='passed',file_count=len(prior),files=prior)
    path = ROOT/'validation/bodyguard-driving-report.json'
    path.write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    print(json.dumps({k:report[k] for k in ('status','build','translation_keys','game_validation')},ensure_ascii=False,indent=2))


if __name__=='__main__': main()
