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
    parser.add_argument('--gameplay-commit', help='Require feature sources and matching INI to equal this commit')
    args = parser.parse_args()
    if 'constexpr bool EntInternalTimeStopEnabled=false;' in (ROOT/'features/time_stop/time_stop.h').read_text(encoding='utf-8'):
        parser.error('Internal time-stop candidates are archived; legacy candidate packaging is paused. Original ZaWarudo binaries stay local.')
    NAME = args.version
    requested_commit = None
    if args.gameplay_commit:
        requested_commit = subprocess.check_output(['git','-C',str(ROOT),'rev-parse',args.gameplay_commit+'^{commit}'],text=True).strip()
        subprocess.run(['git','-C',str(ROOT),'diff','--exit-code',requested_commit,'--','features/','localization/translation.ini'],check=True)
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
    for marker in (b'BodyguardDrive.Label', b'VehicleSeats.Failed', b'[vehicle-seats]', b'[bodyguard-drive]',
                   b'VehicleTeleportGun.Label', b'[vehicle-teleport-gun]', b'RopeGun.Label', b'RopeGun.Busy', b'[rope-gun]',
                   b'event=ray-start', b'target-resolved', b'query-timeout', b'event=input held=',
                   b'raw_vehicle=', b'ride_state=', b'transition-or-inconsistent', b'source-state-unsettled', b'npc-exit-observed'):
        assert marker in data, 'Binary is missing a current feature: '+repr(marker)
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
    rope = json.loads((ROOT/'build/rope-test.json').read_text(encoding='utf-8-sig'))
    time_stop = json.loads((ROOT/'build/time-stop-test.json').read_text(encoding='utf-8-sig'))
    time_stop_source = json.loads((ROOT/'validation/time-stop-source-validation.json').read_text(encoding='utf-8'))
    assert time_stop['status']=='passed'
    for p,h in time_stop['files'].items():assert sha((ROOT/p).read_bytes())==h,'Time-stop tests are stale: '+p
    for p,h in time_stop_source['files'].items():assert sha((ROOT/p).read_bytes())==h,'Time-stop source checkpoint is stale: '+p
    for marker in (b'TimeStop.Label',b'TimeStop.ReaderUnsupported',b'time_stop_toggle',b'time_stop_target',b'KEY_TIME_STOP_TOGGLE',b'world-freeze',b'unsupported-reader'):
        assert marker in data,'Binary is missing time-stop core: '+repr(marker)
    assert b'rope-first-shot-trace.log' not in data,'Production candidate must keep rope tracing compiled out'
    sdk = json.loads((ROOT/'build/bodyguard-sdk.json').read_text(encoding='utf-8-sig'))
    repro = json.loads((ROOT/'build/bodyguard-reproducibility.json').read_text(encoding='utf-8'))
    source_validation = json.loads((ROOT/'validation/bodyguard-driving-report.json').read_text(encoding='utf-8'))
    camera_targeting = source_validation['teleport_camera_targeting']
    ride_state = source_validation['teleport_ride_state']
    teleport_v2 = source_validation.get('teleport_v2')
    seat_force = source_validation.get('seat_force')
    if teleport_v2:
        for marker in (b'obb-scan', b'obb-verification-start', b'dead-driver-leave-issued'):
            assert marker in data, 'Binary is missing teleport V2: '+repr(marker)
    if seat_force:
        for marker in (b'force-clear-issued', b'force-warp-issued', b'force-vacate-confirmed',
                       b'npc-events-released', b'rollback-restored', b'rollback-timeout'):
            assert marker in data, 'Binary is missing forced seat exchange: '+repr(marker)
    assert set(ride_state['states'])=={'on-foot','seated','transition-or-inconsistent'}
    gameplay_commit = subprocess.check_output(['git','-C',str(ROOT),'log','-1','--format=%H','--','features/'],text=True).strip()
    assert camera_targeting['ray_range_m']==2000 and source_validation['rope_gun_policy']['ray_range_m']==500
    for checked in (rope,sdk,repro): assert checked['status']=='passed'
    for checked in (rope,sdk):
        for p,h in checked['files'].items():assert sha((ROOT/p).read_bytes())==h, 'Feature validation is stale: '+p
    for p,h in repro['files'].items():assert sha((SOURCE/p).read_bytes())==h, 'Generated source is stale: '+p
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
    assert sha(patch)==repro['patch_sha256'], 'Package patch differs from verified replay'
    (ROOT/'patches/menu-localization.patch').write_bytes(patch)
    subprocess.run(['git','-C',str(ROOT/'upstream-ent'),'apply','--check',str(ROOT/'patches/menu-localization.patch')],check=True)
    dist = ROOT/'dist'
    dist.mkdir(exist_ok=True)
    source_zip = dist/(NAME+'-source.zip')
    assert not source_zip.exists(), 'Choose a new version; existing source packages are preserved'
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

Includes the driver-seat spawn fix, P11 bodyguard driving, vehicle seat swaps,
the vehicle teleport gun with press-time 2000m asynchronous camera rays, input
retry and diagnostic logging, and the rope gun with R-A/R-B/R-C regressions.
The teleport gun normalizes raw vehicle, membership, sitting, entry and actual
seat evidence into on-foot, seated or unsettled states. Stale raw handles no
longer block confirmed on-foot requests or departed-NPC recovery. Existing
transaction/P11 tolerance and the 1000ms rollback deadline are retained.
The rope gun's ray range remains 500m.
Install BOTH the ASI and its matching translation.ini. The runtime archive's
INSTALL-zh-CN.md and manifest.json describe this compiled candidate. Some source
documents retain the earlier source-only delivery status as historical context.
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
    if teleport_v2 or seat_force:
        build_note+='''
This candidate additionally includes teleport V2 native-first / loaded-entity
hybrid OBB targeting, driver-first seating with a separate dead-driver stage,
and forced seat exchange for ordinary NPCs, bodyguards and unknown drivers.
Forced seat exchange uses immediate task clearing and, when needed, an outside
coordinate move before verified insertion. Cleared AI tasks are not restored.
Only the tri-state ride reader is shared; teleport and seat-exchange business
policies remain separate. Normal/recovery windows remain 1000ms each.
The historical source-only validation report is a pre-build checkpoint. This
archive's runtime manifest is the evidence for the newly compiled ASI.
'''
    project_files = [ROOT/'README.md',ROOT/'NOTICE.md',ROOT/'LICENSE.md']
    for folder in ('scripts','tests','features','localization','review-data','docs','third-party-notices'):
        project_files += [p for p in (ROOT/folder).rglob('*') if p.is_file() and '__pycache__' not in p.parts
                          and p.suffix in ('.py','.ps1','.cpp','.h','.rc','.txt','.json','.ini','.tsv','.md')
                          and p.name not in ('existing-source.json','missing-proposals.json')]
    project_files += list(ROOT.glob('ENT_*.md'))
    project_files += [ROOT/'validation/bodyguard-driving-report.json']
    project_files += [ROOT/'validation/time-stop-source-validation.json',ROOT/'validation/time-stop-upstream-materials.json']
    build_note+='''
This candidate includes independently implemented time-stop core behavior based
on the ZaWarudo 1.3 release: J toggles world freeze, G targets entities, and the
ENT Time Options menu provides settings. Original ZaWarudo binaries/audio are
not redistributed. Complete projectile/fuse behavior and native physics remain
open validation gates; see localization-project/docs/time-stop.md. Version-gated
read-only layout access is attributed in third-party-notices/time-stop-shvdne.txt.
The local workspace has uncommitted source changes: the recorded HEAD identifies
the base, while source-sha256.json identifies the corresponding source snapshot.
Production rope tracing stays compiled out. Preserve personal XML bindings and DB.
'''
    with zipfile.ZipFile(source_zip,'w',zipfile.ZIP_DEFLATED) as z:
        for p in selected:
            z.write(SOURCE/p,'source/'+p)
        for p in sorted(set(project_files)):
            z.write(p,'localization-project/'+p.relative_to(ROOT).as_posix())
        z.writestr('BUILD.md',build_note)
        z.writestr('source-sha256.json',json.dumps(source_hashes,indent=2)+'\n')
    install_note = f'''# {NAME}

这是包含 P11 保镖战斗驾驶、座位交换、载具传送枪和绳索枪的候选构建，包含 {gameplay_commit[:7]} 的乘车状态修复、传送枪相机射线修复及绳索枪 R-A/R-B/R-C 修订。已通过 Release/x64 编译及离线测试，本次新构建尚未游戏实测。

1. 退出 GTA V，备份原来的 ASI 和翻译表。
2. 将 EnhancedNativeTrainer.asi 复制到游戏根目录。
3. 将 Enhanced Native Trainer/translation.ini 复制到游戏目录下同名子目录并覆盖。
4. 保留原有 ScriptHookV、ASI Loader、配置和资源文件；在故事模式中测试。

两份文件必须配套。本包 INI 含 {key_count} 个键。旧 ASI 无法仅通过更换 INI 获得新功能。
保镖菜单末尾的一行用于驾驶模式选择与启停；载具座位菜单和换座快捷键支持有界 NPC 座位交换。
武器菜单启用「绳索枪」后持信号枪，两次独立射击选择 A、B。默认按 Ctrl+Shift 配合下列主键：

| 主键 | 动作 |
|---|---|
| F7 / F8 | 按住收紧 / 放松 |
| F9 | 单条 / 全部范围 |
| F10 | 准星选择绳索 |
| F11 | 将待选 A 连接到玩家自身 |
| F12 | 解除选中 |
| PageUp / PageDown | 解除最新 / 全部 |

键位可通过原 ENT XML 配置及热键菜单修改。保留个人配置，不需要覆盖 ent-config.xml；缺省专用键由 ASI 初始化。
在途射线期间连接自身会被拒绝；满额仍可取消同一挂点；同车换座后需松开相关按键再操作。
载具传送枪使用电击枪，与原重力枪互斥；剧情任务中可用，具体脚本兼容性未测。
本包已包含 f151f61 的目标识别修复：按下时保存相机位置和方向，发起最大 2000 米异步射线；命中车身或已入座乘员时解析为对应载具，障碍遮挡时拒绝。
识别失败后松开左键再按即可重试；切枪、角色/源车/座位变化会撤销未完成请求。座位优先级、回滚、P11 及绳索枪 500 米范围保持不变。
本包同时修复源车状态误判：结合在车、坐稳、正在入车及实际座位证据，统一区分步行、确认入座和过渡/矛盾状态。确认步行时忽略原始 getter 的旧句柄；过渡或矛盾时拒绝新请求，已有事务保留有界 P11 暂态容忍和 1 秒回滚时限。NPC 离座残留句柄也使用相同判断。
诊断日志位于 ASI 同目录的 Enhanced Native Trainer/ent - log.txt，搜索 [vehicle-teleport-gun] 可查看 input、ray-start、ray-status、target-resolved 和拒绝 reason。
新增 raw_vehicle、actual_seat、in_any_vehicle、sitting_in_any_vehicle、getting_into_vehicle、sitting_in_vehicle、ride_state 和 resolved_vehicle/resolved_seat；事务 NPC 字段带 npc_ 前缀。原实机句柄 1026 持续非零的底层原因仍未确认，需用新日志实测。
2000 米是射线请求上限，实际实体流送、碰撞识别和车内视角仍待实机验证。
出现异常时退出游戏并恢复两份备份。本包未执行自动安装。

验证状态、文件 SHA-256 和对应源码包信息见 manifest.json。游戏内绳索物理、强度校准、驾驶、传送及剧情脚本兼容性均待实测。
'''
    if teleport_v2:
        install_note=install_note.replace('座位优先级、回滚、P11 及绳索枪 500 米范围保持不变。',
            '本包传送枪采用 V2 驾驶座优先策略；回滚、P11 核心及绳索枪 500 米范围保持不变。')
        install_note+='''
## 本候选新增的传送枪 V2

保留原生射线已识别的有效车辆；未识别到有效车辆时，按需在已加载载具池中进行 2000 米 Ray-OBB 候选识别，并以同一请求时限执行异步遮挡复核。不得据此保证 2000 米外实体流送或任意远距识别成功。
入座优先级为：空闲驾驶座、确认腾空的死亡驾驶员座、空闲乘客座、普通 NPC 乘客座、ENT 保镖乘客座。死亡驾驶员保留独立退出观察流程，不删除、复活或使用强制换座的坐标移动。
'''
    if seat_force:
        install_note+='''
## 本候选新增的强制座位交换

普通 NPC、保镖和陌生司机统一强制腾座：立即中断目标任务，必要时使用车外坐标移动；确认步行、实际座位空闲且无待入座任务后，依次移入玩家和原 NPC，并确认双方坐稳。尽可能同帧完成，正常与回滚各 1000ms，不借用第三座位。结束释放本模块新增的临时事件限制；已清除的原始 AI 任务不能完整恢复。
搜索 [vehicle-seats] 可见 force-clear、force-warp、force-vacate-confirmed、实际座位/乘车标志、任务状态，以及 rollback-restored、rollback-timeout 等结果。失败汇总不等于恢复成功，请检查最终乘员位置。
不覆盖个人 ent-config.xml；已配置的 PageUp 加速、PageDown 停车绑定可继续保留。绳索枪的 Ctrl+Shift+PageUp/PageDown 为另一组组合键。
'''
    install_note=install_note.replace(
        '这是包含 P11 保镖战斗驾驶、座位交换、载具传送枪和绳索枪的候选构建，包含 '+gameplay_commit[:7]+' 的乘车状态修复、传送枪相机射线修复及绳索枪 R-A/R-B/R-C 修订。',
        '这是包含时停核心、P11 保镖战斗驾驶、座位交换、载具传送枪和绳索枪的候选构建。基础提交为 '+gameplay_commit[:7]+'；新增源码尚未提交，以对应源码包和文件哈希为准。')
    diagnostic_start=install_note.index('诊断日志位于 ASI 同目录')
    diagnostic_end=install_note.index('2000 米是射线请求上限',diagnostic_start)
    install_note=install_note[:diagnostic_start]+'本包关闭运行时密集诊断和绳索枪逐 Native 追踪。游戏目录中已有的诊断日志是旧版运行记录，不能据此判断本次构建的执行情况。\n'+install_note[diagnostic_end:]
    install_note=install_note.replace('本包未执行自动安装。','压缩包本身不包含自动安装脚本。')
    time_stop_note=('本文件随 '+NAME+' 发布，已完成 Release/x64 编译和离线验证，尚未游戏实测。以下说明保留源码阶段记录；当前编译产物及开放验收项以 manifest.json 为准。\n\n---\n\n').encode('utf-8')+(ROOT/'docs/time-stop.md').read_bytes()
    payloads = {
        'EnhancedNativeTrainer.asi':data,
        'Enhanced Native Trainer/translation.ini':(ROOT/'localization/translation.ini').read_bytes(),
        'INSTALL-zh-CN.md':install_note.encode('utf-8'),
        'LICENSE.md':(ROOT/'LICENSE.md').read_bytes(),
        'NOTICE.md':(ROOT/'NOTICE.md').read_bytes(),
        'TIME-STOP-zh-CN.md':time_stop_note,
        'third-party-notices/time-stop-shvdne.txt':(ROOT/'third-party-notices/time-stop-shvdne.txt').read_bytes(),
    }
    install_note+='''
## 本候选的时停核心

默认 J 切换，G 冻结/释放目标；菜单为“时间选项 → 时停”。专用 XML 键和 ENT 快捷键槽均可重绑定。
这是时停核心候选，不是完整 V1.3 功能验收版；完整弹丸枚举、引信暂停及动画/旋翼 Native 行为仍有待验证项。
使用 Native 修改状态；只读字段要求版本门槛和运行时校验。未知版本/校验失败时拒绝启动。
绳索枪保持当前数据库中的关闭状态，运行时密集诊断保持关闭。安装只替换 ASI 与翻译 INI，不替换个人 XML 或数据库。
对应源码以文件哈希为准，不能将基础 HEAD 误认为全部功能已经提交的源码版本。
'''
    payloads['INSTALL-zh-CN.md']=install_note.encode('utf-8')
    manifest = dict(version=NAME,status='candidate_pending_in_game_validation',
                    working_tree_dirty=bool(subprocess.check_output(['git','-C',str(ROOT),'status','--porcelain'])),
                    source_commit=subprocess.check_output(['git','-C',str(ROOT),'rev-parse','HEAD'],text=True).strip(),
                    created_at=datetime.datetime.now(datetime.timezone(datetime.timedelta(hours=8))).isoformat(),
                    upstream_commit='d1356bcbb96c61ea39e775bd286e51c8adb01ae2',
                    review_commit='e0ac25bac85c20451617d94f52815477b52091df',
                    build=dict(configuration='Release',platform='x64',toolset=toolchain['PlatformToolSet'],
                               msvc_tools_version=toolchain['VCToolsVersion'],windows_sdk=toolchain['TargetPlatformVersion'],errors=0,warnings=0),
                    pe=dict(machine='AMD64',dll=True),validation=validation,
                    runtime_test=runtime,bodyguard_test=driving,rope_test=rope,sdk_syntax_check=sdk,reproducibility=repro,
                    time_stop_test=time_stop,time_stop_source_checkpoint=dict(path='validation/time-stop-source-validation.json',sha256=sha((ROOT/'validation/time-stop-source-validation.json').read_bytes())),
                    time_stop=dict(stage='core_candidate',default_toggle_key='J',open_gates=time_stop_source['open_gates'],game_validation='not_run'),
                    diagnostics=dict(rope_diagnostics_compiled=False,runtime_debug_log_enabled=False),
                    controller_assertions={label:int(re.search(r'(\d+) assertions',checked['result']).group(1))
                                           for label,checked in (('bodyguard_seat_teleport',driving),('rope',rope))},
                    controller_assertions_breakdown=source_validation.get('controller_assertions'),
                    gameplay_commit=gameplay_commit,requested_gameplay_commit=requested_commit,
                    teleport_camera_targeting=camera_targeting,teleport_ride_state=ride_state,
                    teleport_v2=teleport_v2,seat_force=seat_force,
                    source_validation_checkpoint=dict(path='validation/bodyguard-driving-report.json',
                        sha256=sha((ROOT/'validation/bodyguard-driving-report.json').read_bytes()),
                        status=source_validation['status'],kind='historical_pre_build_source_validation'),
                    packaging_recipe=dict(path='scripts/package.py',sha256=sha(Path(__file__).read_bytes()),
                        modified_after_gameplay_commit=bool(subprocess.check_output(['git','-C',str(ROOT),'diff','--','scripts/package.py']))),
                    rope_ray_range_m=source_validation['rope_gun_policy']['ray_range_m'],
                    source_patch_sha256=sha(patch),
                    source_archive=dict(filename=source_zip.name,sha256=sha(source_zip.read_bytes())),
                    source_files=source_hashes,
                    files={p:dict(bytes=len(b),sha256=sha(b)) for p,b in payloads.items()})
    manifest_bytes=(json.dumps(manifest,ensure_ascii=False,indent=2)+'\n').encode('utf-8')
    candidate=dist/NAME
    candidate.mkdir(exist_ok=True)
    for p,b in payloads.items():
        target=candidate/p;target.parent.mkdir(parents=True,exist_ok=True);target.write_bytes(b)
    (candidate/'manifest.json').write_bytes(manifest_bytes)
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
