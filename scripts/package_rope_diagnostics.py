"""Package the opt-in Release rope diagnostic ASI; never install game files."""
from pathlib import Path
from datetime import datetime,timezone,timedelta
import argparse
import hashlib
import json
import struct
import subprocess
import zipfile

ROOT=Path(__file__).resolve().parents[1]
def sha(data):return hashlib.sha256(data).hexdigest()
def load(path):return json.loads((ROOT/path).read_text(encoding='utf-8-sig'))
def verify_receipt(path):
    report=load(path)
    assert report['status']=='passed',path
    for file,digest in report.get('files',{}).items():assert sha((ROOT/file).read_bytes())==digest,'Stale verification: '+file
    return report

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--version',default='ENT-58.0-rope-light-diag-rc1')
    parser.add_argument('--seat-dead-driver-fix',action='store_true',help='Include the independently validated same-car corpse-driver fix')
    args=parser.parse_args();name=args.version
    if args.seat_dead_driver_fix and name=='ENT-58.0-rope-light-diag-rc1':name='ENT-58.0-seat-dead-driver-rope-diag-rc1'
    assert name.startswith('ENT-') and all(c.isalnum() or c in '-_.' for c in name)
    asi=ROOT/'build/candidates/rope-light/bin/EnhancedNativeTrainer.asi'
    binary=asi.read_bytes();pe=struct.unpack_from('<I',binary,0x3c)[0]
    assert binary[:2]==b'MZ' and binary[pe:pe+4]==b'PE\0\0'
    assert struct.unpack_from('<H',binary,pe+4)[0]==0x8664
    assert struct.unpack_from('<H',binary,pe+22)[0]&0x2000
    assert b'rope-native-ring-' in binary and b'[rope-trace]' in binary
    assert b'rope-first-shot-trace.log' not in binary
    assert 'EntInternalTimeStopEnabled=false' in (ROOT/'features/time_stop/time_stop.h').read_text(encoding='utf-8')
    assert 'const bool DEBUG_LOG_ENABLED = false;' in (ROOT/'build/source/EnhancedNativeTrainer/src/debug/debuglog.h').read_text(encoding='utf-8')
    for path in (ROOT/'build/source/EnhancedNativeTrainer/src').rglob('*'):
        if path.suffix in ['.cpp','.h']:assert path.stat().st_mtime<=asi.stat().st_mtime,'Source newer than ASI: '+str(path)
    receipts={label:verify_receipt(path) for label,path in {
        'rope':'build/rope-test.json','ring_recovery':'build/rope-trace-flush.json',
        'other_controllers':'build/bodyguard-test.json','translation':'build/runtime-test.json'}.items()}
    repro=load('build/bodyguard-reproducibility.json')
    assert repro['status']=='passed' and repro['idempotent'] and repro['patch_replay_byte_identical']
    for file,digest in repro['files'].items():assert sha((ROOT/'build/source'/file).read_bytes())==digest,'Stale patch replay: '+file
    assert sha((ROOT/'patches/menu-localization.patch').read_bytes())==repro['patch_sha256']
    static=load('build/rope-trace-static.json')
    assert static['gameplay_tokens_identical'] and static['native_hashes_verified']==48
    source_paths=sorted([p.relative_to(ROOT).as_posix() for p in (ROOT/'features/rope_gun').glob('*') if p.is_file()]+[
        'scripts/build.ps1','scripts/integrate.py','scripts/integrate_rope_gun.py','scripts/analyze_rope_trace.py',
        'scripts/check_rope_trace.py','scripts/check_rope_trace_flush.py','scripts/test_rope_trace_flush.ps1',
        'scripts/package_rope_diagnostics.py','tests/rope_gun_test.cpp','tests/rope_trace_cases.h','tests/rope_trace_file_test.cpp'])
    if args.seat_dead_driver_fix:
        source_paths+=['features/vehicle_seats/vehicle_seats.cpp','features/vehicle_seats/vehicle_seats.h',
            'features/vehicle_seats/vehicle_ride_state.h','tests/vehicle_seat_corpse_cases.h',
            'tests/bodyguard_drive_test.cpp','scripts/test_bodyguard_drive.ps1']
        assert load('build/seat-corpse-red.json')['status']=='reproduced_before_fix'
    head=subprocess.check_output(['git','-C',str(ROOT),'rev-parse','HEAD'],text=True).strip()
    for path in source_paths:
        committed=subprocess.check_output(['git','-C',str(ROOT),'show',head+':'+path])
        assert committed==(ROOT/path).read_bytes(),'Commit the validated diagnostic source before packaging: '+path
    protected=load('build/seat-dead-driver-protected-before.json' if args.seat_dead_driver_fix else 'build/rope-light-protected-before.json')
    for file,meta in protected.items():assert sha(Path(file).read_bytes())==meta['sha256'],'Installed file changed: '+file
    raw_log=(ROOT/'build/localized-build.log').read_bytes()
    log=raw_log.decode('utf-16' if raw_log.startswith((b'\xff\xfe',b'\xfe\xff')) else 'utf-8-sig',errors='replace')
    assert ': error ' not in log and ': warning ' not in log and 'EnhancedNativeTrainer.asi' in log
    payload={'EnhancedNativeTrainer.asi':binary,'rope-diagnostics/analyze_rope_trace.py':(ROOT/'scripts/analyze_rope_trace.py').read_bytes()}
    note='''# 绳索枪轻量专项诊断候选（尚未安装）

只用于定位崩溃，没有修改绳索 Native 参数或玩法逻辑。
本包不包含 ZaWarudo、INI、音效或用户数据库。

等待用户授权后：退出游戏，将原 EnhancedNativeTrainer.asi 备份到游戏目录外，
再把本包内容复制到 GTA V Enhanced 根目录。只替换 ASI，不覆盖任何个人配置。
当前诊断构建仍是 Release；ENT 全局调试关闭，绳索枪未启用时不采集。

复现后保存同一会话的 ScriptHookV.log，以及
Enhanced Native Trainer/rope-native-ring-<pid>-<tick>.bin。
双击 rope-diagnostics/Decode-Rope-Trace.cmd（需要 Python），会输出
decoded-rope-trace.txt 与 rope-analysis.json；也可手动执行：
python rope-diagnostics/analyze_rope_trace.py "Enhanced Native Trainer" --text decoded-rope-trace.txt --json rope-analysis.json

映射文件固定为 16 MiB + 4 KiB，保留最后 8192 条完整记录。
进程异常/强制结束后的恢复已离线验证，不承诺断电或系统故障时不丢记录。
没有逐条开关文件或强制刷盘；存在绳索时仍会记录维护调用，实机性能尚未验证。
last_unmatched_pre 表示被中断的调用窗口，不单凭地址或一条 PRE 认定根因。

取证完成后退出游戏，换回备份 ASI 即可撤销诊断。
'''
    if args.seat_dead_driver_fix:
        note=note.replace('# 绳索枪轻量专项诊断候选（尚未安装）',
            '# 同车死亡驾驶员腾座修复（保留绳索枪诊断，尚未安装）')
        note=note.replace('只用于定位崩溃，没有修改绳索 Native 参数或玩法逻辑。',
            '保留已安装的绳索枪轻量诊断，并修复同车切换到被尸体占据的驾驶位。\n'
            '确认非玩家驾驶员已经死亡后，单次清理任务并尝试移到车外；确认座位空出、尸体在车外后，玩家才入座。\n'
            '尸体保留在车外，不复活、不删除、不重新放入乘客座；活人交换和跨车传送逻辑保留。\n'
            '绳索 Native 参数和执行顺序保持不变；源码回归通过，实际引擎腾座效果尚待游戏验证。')
    payload['INSTALL-zh-CN.md']=note.encode('utf-8-sig')
    payload['rope-diagnostics/Decode-Rope-Trace.cmd']=('@echo off\r\npython "%~dp0analyze_rope_trace.py" "%~dp0..\\Enhanced Native Trainer" --text "%~dp0decoded-rope-trace.txt" --json "%~dp0rope-analysis.json"\r\npause\r\n').encode('ascii')
    manifest={
        'version':name,'status':'seat_fix_candidate_pending_install_authorization' if args.seat_dead_driver_fix else 'diagnostic_candidate_pending_install_authorization','created_at':datetime.now(timezone(timedelta(hours=8))).isoformat(),
        'source_commit':head,'upstream_commit':'d1356bcbb96c61ea39e775bd286e51c8adb01ae2',
        'configuration':'Release/x64','rope_diagnostics':True,'global_debug_enabled':False,'ent_internal_time_stop_enabled':False,
        'seat_dead_driver_fix':args.seat_dead_driver_fix,
        'asi_sha256':sha(binary),'asi_bytes':len(binary),'source_files':{p:sha((ROOT/p).read_bytes()) for p in source_paths},
        'gameplay_equivalence':static,'ring':{'capacity':8192,'slot_bytes':2048,'header_bytes':4096,'per_record_file_io':False,'per_record_flush':False},
        'test_receipts':{key:{'status':r['status'],'result':r.get('result'),'release_result':r.get('release_result')} for key,r in receipts.items()},
        'recovery_modes':[{k:v for k,v in row.items() if k in ['mode','exit_code','analysis_status','stdout']} for row in receipts['ring_recovery']['results']],
        'patch_replay_sha256':repro['patch_sha256'],'game_files_verified_unchanged':len(protected),
        'game_started':False,'game_installation_modified':False,'in_game_validation':'not_run',
        'files':{p:{'bytes':len(b),'sha256':sha(b)} for p,b in payload.items()}}
    payload['manifest.json']=(json.dumps(manifest,indent=2,ensure_ascii=False)+'\n').encode('utf-8')
    destination=ROOT/'dist'/name;destination.mkdir(parents=True,exist_ok=False)
    for relative,data in payload.items():
        path=destination/relative;path.parent.mkdir(parents=True,exist_ok=True);path.write_bytes(data)
    archive=ROOT/'dist'/(name+'.zip')
    assert not archive.exists(),'Use a new package version'
    with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED) as z:
        for relative,data in payload.items():z.writestr(relative,data)
    with zipfile.ZipFile(archive) as z:
        assert z.testzip() is None and set(z.namelist())==set(payload)
        for relative,data in payload.items():assert z.read(relative)==data
    manifest['archive']={'path':archive.relative_to(ROOT).as_posix(),'sha256':sha(archive.read_bytes()),'bytes':archive.stat().st_size}
    receipt='validation/seat-dead-driver-package.json' if args.seat_dead_driver_fix else 'validation/rope-lightweight-diagnostics.json'
    (ROOT/receipt).write_text(json.dumps(manifest,indent=2,ensure_ascii=False)+'\n',encoding='utf-8',newline='\n')
    print(json.dumps({'package':str(archive),'sha256':manifest['archive']['sha256'],'asi_sha256':sha(binary),'installed':False},indent=2))

if __name__=='__main__':main()
