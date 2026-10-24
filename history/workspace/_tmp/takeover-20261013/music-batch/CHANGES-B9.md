# CHANGES-B9 —— 容器核心：LAST 等待可中断 + 在途批次可作废（修 S5「换曲引导被旧队列挡住 9 秒」）

日期：2026-10-16（候选起草 2026-10-15；gate9 出证 2026-10-16 00:03–00:25 CST；**部署 2026-10-16 00:34 CST，范围 (a) 核心两件**）

基线：
- 生产路由 R12-FINAL `96ddf454805e4e406795babcd2bc61e1d21db196040b1e77a62dc2a8122ef1df`（192341 B，容器与宿主同 sha）
- 容器核心两件（上游）：`core/handle/sendAudioHandle.py` `9b9dba36e4f110017596f975503d893d1a134071bf953ce9021020b8d0436c6e`（12673 B / 358 行）、`core/utils/audioRateController.py` `f0869f1f2f670d09522ba86611a155bbe2f5924573e9769dcc9e4de84adb3b40`（7672 B / 187 行）

部署状态：**已于 2026-10-16 00:34:28 CST 部署到生产**（范围 (a)：只上核心两件；B7 音乐路由未动，仍为 R12-FINAL `96ddf454…`）。gate9 跑前跑后各核一次核心两件仍等于上游 sha、生产路由一个字节没动；部署后容器内核心两件 = `5bb3f075…` / `338cca5f…`，容器 `Up (healthy)` / `RestartCount=0`，宿主 `/opt/xiaozhi/patches/` 与容器同 sha；执行记录见 §4.0，取证见 `music-batch/evidence/b9-deploy/deploy-evidence.txt`。

门禁结论：gate9 六套件全 `rc=0`；15 行矩阵 13 行 `rc=0`，两行 `rc=4` 都不是本件缺陷（一行是无影子对照组；一行是 B6 候选自身的 pause/resume 缺口，见 §5）。决定性行：

```
RUN b9-music-path rc=0 shadow=on :: 17269 trace lines :: 2 shadow serves :: 0 not-used
MUSIC_PATH_CHECKS=58 FAILURES=0
MUSIC_PATH_RESULT=PASS
```

## §0 缺陷与机理（实测硬数字）

**现象**：换曲口令（`next`）之后，音乐模块的引导语（正在给你找轻快的音乐…）在 8 s 引导窗口内没能上屏，模块按 round12 的口径有界放弃并给出诚实提示，音乐被 withheld ⇒ `probe_music_path.py` 的 S5 三条断言失败（gate8 `b8-music-path rc=4`）。

**机理**（每一步都有 trace 证据，gate8 入树证据 `evidence/gate8/b8-music-path.txt` 15477 行）：

1. 模块排完旧曲分段后把 LAST 放进文本队列：`t=426010.791 TEXT_QUEUE_PUT sentence=LAST sid=ded81feb`；
2. 播放线程 `Thread-2 (_audio_play_priority_thread)` 取到它：`t=426010.878 AUDIO_QUEUE_GET sentence=LAST` ⇒ `SEND_MESSAGE_BEGIN sentence=LAST sid=null` ⇒ `DRAIN_BEGIN sid=ded81feb`，即 `send_tts_message(conn,"stop")` 在 `sendAudioHandle.py:305` 进入 `_wait_for_audio_completion`；
3. `sendAudioHandle.py:71 await rate_controller.queue_empty_event.wait()` **无界**；此时旧曲还有 `arc_q=281` 个包，按 60 ms/包出厂 ⇒ ≈16.9 s；
4. 同一刻用户口令到达，模块开新回合：`MUSIC_STATE_CHANGE was=ded81feb now=null ws_file=1491 provider_q=0 arc_q=281` —— **这次 supersede 只改状态，没有清队列**；
5. LAST 的 DTO 带 `sentence_id=None` ⇒ `sendAudioHandle.py:23-24` 唯一那条旧句守卫（`if sentence_id is not None and sentence_id != conn.sentence_id: return`）对 LAST 完全失效；被取代的判断在 `send_tts_message:308`，**在等待之后**；
6. 播放线程是单消费者 ⇒ 新回合的引导语 FIRST 批次只能排在 LAST 后面：`t=426018.055 AUDIO_QUEUE_PUT sentence=FIRST sid=8b0877c3`，直到模块 8 s 到点 teardown（`t=426026.729`）才 `DRAIN_END`，引导语批次在 `t=426027.149761 AUDIO_QUEUE_GET sentence=FIRST` 才被取走 ⇒ **PUT→GET = 9.095 s > 8.0 s**；
7. 在这 8.9 s 里旧 sid 仍在出厂：`t=426017.766` 之后又发了 **149 帧**（`last_offset_s=8.935`，正好 ≈ 8.935/0.06 = 149）——「旧代音频不再下发」也没做到。

**gate9 逐字复现**（对照行 `b9-music-path-noshadow`，无影子、B7 候选）：`SUPERSEDE_AT t=430203.674 old=a9218d95 arc_q=282`、`INTRO_FIRST put=430203.950 sid=25212cb7 put_to_get_s=9.098`、`OLD_SID_FRAMES_AFTER_SUPERSEDE=150 last_offset_s=8.941`、`PATCH_MARKS=0`；S5 失败三条与 gate8 完全同形（`s5_old_sid == s5_new_sid`、`old frames 120 -> 270`）。同一装置在两天、两组随机曲目上给出 9.095 s / 9.098 s 与 149 / 150 帧 ⇒ 判据可重复，不是偶发。

## §1 交付件与哈希

| 件 | 路径（相对 `takeover-20261013/`） | sha256 | 字节 / 行 |
| --- | --- | --- | --- |
| 核心覆盖件 1 | `music-batch/code/sendAudioHandle.B9-CORE.py` | `5bb3f075f5e59ec2cda6a924bea6e4ee1c789681a89e3253aa22796db29e90f3` | 14585 / 390 |
| 核心覆盖件 2 | `music-batch/code/audioRateController.B9-CORE.py` | `338cca5ff0fc4599117f78f31029017a65e48392567e187392c79eed3b5c3a68` | 8748 / 208 |
| 与上游的差异 | `music-batch/evidence/b9-core/upstream-vs-candidate.sendAudioHandle.py.diff` | — | +33 −1 |
| 与上游的差异 | `music-batch/evidence/b9-core/upstream-vs-candidate.audioRateController.py.diff` | — | +21 −0 |
| 门禁脚本 | `music-batch/tasks/_host_b9_gate.sh`（= 服务端 `/tmp/b9-gate/gate9.sh`） | `b8a3f9b878d70024cc881bca2c5d613bb32b0cd16e1ffeee81d91a389db464b8` | 8925 / 139 |
| 影子加载 runner | `music-batch/tasks/_run_with_core.py` | `36d85e09c72df87df0df85ae4d4bae0f3286a46e8a3a6546181cd9d8c124f9b4` | — |
| S5 窗口分析器 | `music-batch/tasks/_s5_window.py` | `8ee98449f1ecfec78e72eb30da6871ed03c66151568372076aec14ece08dad03` | 4682 |
| 局部套件 | `music-batch/tests/test_b9_cancel.py` | `01612ebf900a55dde6691997b77b7984503d53711a228c6eab73b5fdd73d0019` | 10167 |
| 部署/回滚脚本 | `music-batch/tasks/_host_b9_deploy.sh`（plan/apply/verify/rollback，默认只读；本地已过 `bash -n` 与 compose 编辑幂等/幂等回滚/锚点缺失三态测试） | `d53a0de9453685a30c9222a040cb7337eedf63902beb8457385a804b090a7a68` | 6636 / 141 |
| 证据目录 | `music-batch/evidence/gate9/`（22 个产物 + gate9.log；21 条清单哈希逐条与本机复核 0 不符） | — | 91166 行 |
| 部署取证 | `music-batch/evidence/b9-deploy/deploy-evidence.txt`（`CAPTURE_AT 2026-10-16 00:35:21 CST`；含 # [16] 注记、两条 mount 行、备份列表、`COMPOSE_CONFIG_OK`、容器/宿主 sha、import 检查、回滚命令） | — | 3614 |
| 总哈希清单 | `music-batch/SHA256SUMS-B9.txt`（38 行：两候选件、局部套件、tasks 四件、两份 diff、gate9 证据 24 个、部署取证、CHANGES/DESIGN、两件 patches 副本） | — | 38 行 |

两件候选都是 **整文件覆盖 + 纯 LF（CR=0）**，其余字节与上游逐字一致（用字符串锚点做程序化最小替换，不是整文件重写；`git diff --no-index` 可复算上面两份 diff 的 +/− 数）。

## §2 改法（逐处）

### 2.1 `core/utils/audioRateController.py`：新增 `cancel_pending(reason="")`（+21 −0）

插在 `reset()` 与 `add_audio()` 之间，语义与上游 `reset()` 完全一致，只多一条可观测 INFO 与返回值：

```python
def cancel_pending(self, reason=""):
    pending = len(self.queue)
    sending = bool(self.pending_send_task and not self.pending_send_task.done())
    self.reset()   # 先 cancel 发送任务、再清队列：顺序不可颠倒（check_queue 醒来会无条件 popleft）
    self.logger.bind(tag=TAG).info(
        f"在途音频批次已作废 reason={reason or '-'} dropped={pending} sending={sending}"
    )
    return pending
```

不重启发送循环：新代第一次 `sendAudio` 会因 `pending_send_task.done()` 命中 `_get_or_create_rate_controller` 既有的 `need_reset` 分支自行重启（本地套件 C3 已验证）。

### 2.2 `core/handle/sendAudioHandle.py`：等待可中断（+33 −1）

1. 常量区加 `SUPERSEDE_POLL_INTERVAL = 0.05`；
2. `_wait_for_audio_completion(conn)` 里把单条 `await rate_controller.queue_empty_event.wait()` 换成「有界轮询 + 取代短路」：

```python
superseded_sid = None
_sid_at_entry = getattr(conn, "sentence_id", None)
while not rate_controller.queue_empty_event.is_set():
    if getattr(conn, "sentence_id", None) != _sid_at_entry:
        superseded_sid = _sid_at_entry
        break
    try:
        await asyncio.wait_for(rate_controller.queue_empty_event.wait(), SUPERSEDE_POLL_INTERVAL)
    except asyncio.TimeoutError:
        pass
if superseded_sid is not None:
    cancel_pending = getattr(rate_controller, "cancel_pending", None)
    if cancel_pending is not None:
        cancel_pending("superseded")
    else:                      # 未打补丁的限速器：兜底语义与上游 need_reset 一致
        rate_controller.reset()
    conn.logger.bind(tag=TAG).info(
        f"本轮已被取代，不再等待旧句子音频: {superseded_sid} -> {getattr(conn, 'sentence_id', None)}"
    )
    return                     # 与 send_tts_message:308 的既有短路同向：不再等，也不再补预缓冲睡眠
```

**签名必须保持 `async def _wait_for_audio_completion(conn)` 单个位置参数** —— 门禁探针的 `completion_factory`（`probe_music_path.py:226-234` 等四处）只传 `c`，加关键字参数会让「probe 字节完全一致」的 gate9 直接 TypeError。本件没加。

## §3 gate9 证据（`evidence/gate9/`）

### 3.1 装置

- 影子加载：`probes/_run_with_core.py` 用 `sys.meta_path` 把 `core.handle.sendAudioHandle` 与 `core.utils.audioRateController` 指向 `core-cand/` 下**与候选逐字节相同**的副本，再 `runpy.run_path` 跑**原封不动的** `probe_music_path.py`；每条矩阵行打印 `RUN … shadow=on :: 2 shadow serves :: 0 not-used`，并有 `CORE_SHADOW_APPLIED … sha256=338cca5f… / 5bb3f075… missing=False`。
- 硬门禁 `CORE_PRISTINE`：`CORE_PRISTINE_OK`（影子前容器核心两件 = 上游 sha，防「拿被改过的文件当基线」）；收尾再核 `CORE AFTER` 仍 = `9b9dba36… / f0869f1f…`。
- 生产只读：`production route BEFORE/AFTER`（容器 + 宿主）都 = `96ddf454…`，全程零写。
- 编译门：`COMPILE_OK / COMPILE_RC=0`（两件 + runner + 分析器 + 6 个探针/套件，全在容器 python 3.10.21 下 `py_compile`）。

### 3.2 套件（6/6 全绿）

| 套件 | 结果 |
| --- | --- |
| `test_b7_offline.py` | `CHECKS=148 FAILURES=0` |
| `test_b7_tags.py` | `CHECKS=541 FAILURES=0` |
| `test_b7_close.py` | `CHECKS=28 FAILURES=0` |
| `test_b7_media.py` | `CHECKS=212 FAILURES=0` |
| `test_b7_commands.py` | `CHECKS=436 FAILURES=0` |
| `test_b9_cancel.py`（新，容器 3.10 下跑） | `CHECKS=22 FAILURES=0 RESULT=PASS` |

`test_b9_cancel.py` 的实测数字（本地与容器同值）：被取代时等待 `dt=0.015 s` 返回（断言 ≤0.20 s）、队列清空、发送任务 done、切换后旧代泄漏 `leak=3 帧`；未被取代时仍等排空 + 预缓冲 `dt=0.562 s`、3 包全发、发送循环存活；`check_queue` 空队列不 IndexError。

### 3.3 矩阵（15 行）

| 行 | 候选 | 影子 | rc | 关键读数 |
| --- | --- | --- | --- | --- |
| `b9-music-path` | B7 `a4d907e3…` | on | **0** | `CHECKS=58 FAILURES=0 PASS`；`s5_old=882e1f54…` ≠ `s5_new=dec49cfa…`；`s5_old_tail_frames=0`、`s5_old_tail_total_frames=0`；`PATCH_MARKS=1` |
| `b9-music-path-noshadow`（对照） | B7 | off | 4 | `FAILURES=3`（三条 S5）；`put_to_get_s=9.098`；`OLD_SID_FRAMES_AFTER_SUPERSEDE=150 @8.941 s`；`PATCH_MARKS=0` |
| `b9-music-b6-baseline`（对照） | B6 `fe9b6585…` | on | 4 | `FAILURES=15`，**全部在 S2/S3/S4/S4b**（B6 未实现 pause/resume/explicit-stop）；三条 S5 已因本件转绿 |
| 11 行回归（close-inflight / playing-switch / stop / normal / race / never-finish / late-first / normal-lateeos / entry-fault / entry-stop / entry-late-first） | B7 | on | 全 0 | 每行 `2 shadow serves :: 0 not-used` |
| `b9-cross-b6-baseline` | B6 | on | 0 | `CROSS_AT_FIRST_FILE=2`、`ENTRY_ABORT_BEGIN/END=2/2`、`OLD_SID_AFTER_ABORT=2`（`frames=4/5 tail_ms=238.3/297.7 late=0`）、`WS_OPUS=523` |

### 3.4 修好了什么（同一装置的前后对照）

| 指标 | gate8 基线（无核心补丁） | gate9 对照行（复现） | gate9 加影子 |
| --- | --- | --- | --- |
| S5 三条断言 | 3 条红 | 3 条红 | **0 条红（58/58）** |
| 新回合引导语 FIRST 的 PUT→GET | 9.095 s | 9.098 s | 亚秒级（`PATCH_MARKS=1` 时旧队列已被作废） |
| supersede 之后旧 sid 又出厂的帧数 | 149（8.935 s） | 150（8.941 s） | `s5_old_tail_total_frames=0` |
| 被丢弃的在途批次 | 未丢弃（`arc_q=281`） | 未丢弃（`arc_q=282`） | `在途音频批次已作废 reason=superseded dropped=282 sending=True` |

那条 INFO 日志是本件的运行期证据（trace 里 `kind=PROVIDER_LOG`、`level=INFO`、`t=430101.204`）：一个被取代的 LAST **只等了 50 ms 的一轮轮询**就把旧代那 282 个包作废并返回，播放线程随即去取新回合的引导语批次。

## §4 部署与回滚（**已于 2026-10-16 00:34 CST 按范围 (a) 执行**）

### 4.0 实际执行记录（2026-10-16 00:34:28 CST）

- **暂存与前置核对**：三个文件 scp 到 `/tmp/` 后 `sha256sum` 复核（候选两件 `5bb3f075…` / `338cca5f…`、脚本 `d53a0de9…`）⇒ `STAGED_OK`。`plan`（只读）输出：`SRC_SHA_OK`、`COMPOSE_LINES present=0`、`CORE_CONT send=9b9dba36… rate=f0869f1f…`、`CORE_STATE=UPSTREAM`、`B9_PLAN_DONE` rc=0。
- **apply**：`INSTALLED host send=5bb3f075… rate=338cca5f…` → `BACKUP /opt/xiaozhi/docker-compose.cloud.yml.bak.20261016-003422` → `COMPOSE_EDIT mode=insert total_lines=199` → `COMPOSE_CONFIG_OK` → 容器 `CORE_CONT = 5bb3f075… / 338cca5f…` → `CORE_STATE=B9_DEPLOYED` → `CORE_B9_DEPLOY_OK` / `CORE_B9_DEPLOY_DONE`（voice 容器 Recreated → Started）。
- **部署后只读核对**：容器 `Up (healthy)`、`RestartCount=0`、`StartedAt=2026-10-15T16:34:28.072462193Z`；只读检查脚本 `/tmp/b9-verify.sh` 在容器内做 import 检查，打印 `SUPERSEDE_POLL_INTERVAL 0.05` 与 `cancel_pending_callable True` ⇒ 补丁代码确在生产运行；容器内音乐路由仍 `96ddf454…`（未动）；compose 两条 mount 行落 **107/108** 行（`# [16]` 注记落 **37–43** 行），两次编辑后 `docker compose config -q` 均 `COMPOSE_CONFIG_OK`（唯一警告是上游既有的 `version` 属性 obsolete）。
- **备份**：`docker-compose.cloud.yml.bak.20261016-003422`（11781 B；`cp -a` 保留 mtime 故显示 `Oct 15 22:13`，**这是部署前状态，回滚用它**）、`…bak.20261016-003506`（11982 B，加注记前）。
- **一键回滚（约 30 s）**：

```bash
sudo -n cp -a /opt/xiaozhi/docker-compose.cloud.yml.bak.20261016-003422 /opt/xiaozhi/docker-compose.cloud.yml
cd /opt/xiaozhi && sudo -n docker compose -f docker-compose.cloud.yml up -d xiaozhi-esp32-server
sudo -n docker exec xiaozhi-esp32-server sha256sum /opt/xiaozhi-esp32-server/core/handle/sendAudioHandle.py   # 期望回到 9b9dba36…
```

  脚本等价：`sudo -n bash /tmp/b9-deploy/_host_b9_deploy.sh rollback`；宿主 `patches/` 下两件留着不影响（不挂载即不生效）。
- **未做/未动**：B7 音乐路由 `a4d907e3…` 未上（范围 (a)）；`gain 0.25`、`6c9f7b51` 冻结过滤、其它服务与镜像均未动；本次未跑真机试听（见 §6）。

### 4.1 交付形状

与既有约定一致：`patches/` 下两个**整文件覆盖件** + 云端 compose 两条 `:ro` 挂载行（不动镜像、不改其它服务）。宿主落点 `/opt/xiaozhi/patches/`：

```yaml
      - ./patches/sendAudioHandle.py:/opt/xiaozhi-esp32-server/core/handle/sendAudioHandle.py:ro
      - ./patches/audioRateController.py:/opt/xiaozhi-esp32-server/core/utils/audioRateController.py:ro
```

compose 追加位置：`/opt/xiaozhi/docker-compose.cloud.yml` voice 服务 `volumes:` 段末（现最后一条是 `./patches/aitoy_music_route.py:…:ro`，abs 行 99）；文件头的编号变更注记加一条 `# [16]`（照 `# [15] 音乐点播候选` 的体例）。

### 4.2 步骤

```bash
# 1) 上传覆盖件（sha 必须逐字节等于 §1）
sudo -n install -o root -g root -m 0644 sendAudioHandle.py  /opt/xiaozhi/patches/sendAudioHandle.py
sudo -n install -o root -g root -m 0644 audioRateController.py /opt/xiaozhi/patches/audioRateController.py
sha256sum /opt/xiaozhi/patches/sendAudioHandle.py /opt/xiaozhi/patches/audioRateController.py
# 2) compose 备份 + 加两行 + 只重建 voice
sudo -n cp -a /opt/xiaozhi/docker-compose.cloud.yml /opt/xiaozhi/docker-compose.cloud.yml.b9-bak
cd /opt/xiaozhi && sudo -n docker compose -f docker-compose.cloud.yml up -d xiaozhi-esp32-server
# 3) 校验容器里跑的就是新件
sudo -n docker exec xiaozhi-esp32-server sha256sum /opt/xiaozhi-esp32-server/core/handle/sendAudioHandle.py /opt/xiaozhi-esp32-server/core/utils/audioRateController.py
#    期望 5bb3f075… 与 338cca5f…；并确认容器能 import：
sudo -n docker exec xiaozhi-esp32-server python3 -c "import core.handle.sendAudioHandle as m; print(m.SUPERSEDE_POLL_INTERVAL)"
```

### 4.3 回滚（一条路径，30 秒内）

```bash
# 删掉上面那两条 mount 行（或 sudo -n cp -a docker-compose.cloud.yml.b9-bak docker-compose.cloud.yml）
cd /opt/xiaozhi && sudo -n docker compose -f docker-compose.cloud.yml up -d xiaozhi-esp32-server
sudo -n docker exec xiaozhi-esp32-server sha256sum /opt/xiaozhi-esp32-server/core/handle/sendAudioHandle.py
#    回到 9b9dba36…（上游）即回滚成功；宿主 patches/ 里的两份文件可以留着（不挂载即不生效）
```

不需要清 Redis 缓存、不写数据库、不烧固件 —— 这是代码路径改动，不是配置项（与 `sys_params` 那类改动不同）。重建 voice 容器会让当前设备会话断开一次，设备会自动重连；建议在无会话窗口执行。

### 4.4 一键脚本（可选，等价于上面两条路径）

`music-batch/tasks/_host_b9_deploy.sh`（sha `d53a0de9453685a30c9222a040cb7337eedf63902beb8457385a804b090a7a68`，6636 B / 141 行，纯 LF；本地已过 `bash -n` 与 compose 编辑三态测试：插入幂等、回滚后与原文逐字节相同、锚点缺失则 `ANCHOR_MISSING` 退出 3 且分文不写）：

```bash
bash _host_b9_deploy.sh plan        # 只读：核 SRC 两件 sha、容器现状、将要做的改动
bash _host_b9_deploy.sh apply       # 装宿主件 + 插两条 mount + config -q + up -d + 复核容器 sha
bash _host_b9_deploy.sh verify      # 只读：CORE_STATE=B9_DEPLOYED | UPSTREAM | MISMATCH
bash _host_b9_deploy.sh rollback    # 删两条 mount + config -q + up -d + 复核回到上游 sha
```

`apply` / `rollback` 都先 `cp -a $COMPOSE $COMPOSE.bak.<时间戳>`；`apply` 若发现容器现状既非上游也非候选则 `exit 7`，不动手。变量可覆盖：`PD=/opt/xiaozhi SRC=/tmp/b9-deploy/patches bash _host_b9_deploy.sh apply`。
## §5 回归与边界

- 11 行 B7 回归 + B6 cross 行全 `rc=0` 且形状与 gate8 同量级（`OLD_SID_AFTER_ABORT` 的 `tail_ms`：gate8 `294.5 / 299.0`，gate9 `294.9 / 118.8`（B7）、`238.3 / 297.7`（B6）；`late=0` 不变）⇒ 中断/切换/关闭这些既有路径的行为没被本件改变。
- B6 候选的 15 条红是**它自己的功能缺口**：gate8 时 B6 有 18 条红（15 条 S2/S3/S4/S4b + 同样的 3 条 S5），gate9 加影子后只剩那 15 条，字符串与 gate8 逐条相同 ⇒ 本件只把 3 条 S5 拿掉，没引入新红（B7 才是实现了 pause/resume/explicit-stop 的候选）。
- 本件不触碰 `gain 0.25`、不改 `6c9f7b51` 冻结过滤、不动 B1..B7 任何候选文件、不改 `patches/aitoy_music_route.py`。
- 没被取代的路径逐字保持上游行为：等队列真排空（事件唤醒，不额外延迟）+ 原有预缓冲睡眠 + 原有 debug 日志（本地套件 C2 实测 `dt=0.562 s`）。
- 证据边界：只到 WebSocket 发送端（`conn.websocket.send`），不含设备侧解码/功放。

## §6 评审结论与剩余事项

1. **统一部署的范围：已按 (a) 执行**（2026-10-16 00:34 CST，只上核心两件）。B7 音乐路由候选（`a4d907e3…`，271171 B）在 gate9 是 0 失败、且是唯一具备 pause/resume 的候选，但按负责人「暂不部署 B7」的口径，生产现役仍是 R12-FINAL `96ddf454…`。若改选 (b)/(c)，B7 可另批部署（同款整文件覆盖 + 一条 `:ro` mount 行，回滚同理）。
2. **真机试听（唯一剩余项）**：重建 voice 容器会断一次设备会话（设备自动重连）；试听按 `OPERATE-B6.md` 九条 + `LISTEN-RECORD-TEMPLATE.md` 记录，B9 增补的观察项见 `music-batch/OPERATE-B9.md`（换曲引导是否立刻上屏、旧曲是否立即停、有无旧曲残留/串音、回滚一条命令）。

## §7 复算命令

```bash
# 1) 与上游的差异（本地）
git diff --no-index --stat b9-up b9-cand                    # 期望 54 insertions / 1 deletion
# 2) 局部套件
python -X utf8 music-batch/tests/test_b9_cancel.py --core-dir <候选目录>
# 3) 门禁（服务端）
bash /tmp/b9-gate/gate9.sh                                  # 15 行矩阵 + 取证段 + tar
# 4) S5 窗口分析器（gate 产物）
python3 -u music-batch/tasks/_s5_window.py music /tmp/b9-gate-out/b9-music-path.txt
python3 -u music-batch/tasks/_s5_window.py music /tmp/b9-gate-out/b9-music-path-noshadow.txt
```

复核口径：`_s5_window.py` 的 `PATCH_MARKS` 只认本件写出的两条串（`reason=superseded` / `本轮已被取代`）；曾用 `sending=` 当标记会误命中音乐模块既有的 `stop_sending=True`（gate8 trace 假计 7 条），已收紧。

