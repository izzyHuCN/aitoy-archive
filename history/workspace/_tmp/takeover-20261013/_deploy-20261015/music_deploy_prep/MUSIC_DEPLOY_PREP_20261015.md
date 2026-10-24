# 音乐点播第五轮：部署准备单（**未部署**，2026-10-15）

本文件只是**准备材料**。截至落笔，服务器上**没有任何与音乐相关的写入**：宿主与容器的 receiveAudioHandle.py 仍是 `ffc624e0…`，docker-compose.cloud.yml 仍是 `233ca92288…`，容器 patches/ 内**没有** aitoy_music_route.py。

## 0. 结论速览

| 项 | 状态 |
| --- | --- |
| 三项部署前提核对（ffmpeg / ReplyLimitedQueue FILE / TTSMessageDTO 签名） | 全部通过（§1） |
| 最小接入 diff（模块挂载 + env + hook 两处） | 已生成并**双向逐字节验证**（§2） |
| 容器内干跑探针（临时件，零网络、零服务动作） | PROBE_EXIT=0（§4） |
| 开关形态 | `AITOY_MUSIC=0` 默认关闭；只有写入 .env 并重建 voice 才生效（§3） |
| 部署执行 | **未执行**，等放行；步骤见 §5，回滚见 §7 |

## 1. 只读前置核对（2026-10-15 服务器实测）

| 项目 | 实测 | 结论 |
| --- | --- | --- |
| 容器内 ffmpeg | `/usr/bin/ffmpeg`，ffmpeg version 7.1.5-0+deb13u1 | trim_to_wav 可做**真转码**（不是空跑） |
| ReplyLimitedQueue 是否放行 FILE | `patches/aitoy_reply_limit.py` 3108 B / `101ad4ce…`；`put()` 首判 `kind = getattr(getattr(item, "content_type", None), "value", None)`，`if kind != "TEXT": self._queue.put(...); return None` | **FILE / ACTION 一律直接放行**，音乐投递的 `ContentType.FILE` 不会被 150 字上限截断或计字 |
| TTSMessageDTO 签名 | `(sentence_id: str, sentence_type: SentenceType, content_type: ContentType, content_detail: Optional[str] = None, content_file: Optional[str] = None)`（core.providers.tts.dto.dto） | 模块 `_dto()` 的调用形态可用；枚举 SentenceType=[FIRST,MIDDLE,LAST]、ContentType=[TEXT,FILE,ACTION] |
| 容器工作目录 | 镜像 WorkDir 与 PID1 cwd 均为 `/opt/xiaozhi-esp32-server` | 模块默认相对路径 `data/…` 落在挂载卷内（宿主 `/opt/xiaozhi/data`） |
| 容器身份与 data 写权限 | `uid=0(root)`；data 目录 touch 测试成功 | 台账可直接追加 |
| 现役 hook | 宿主与容器均为 `ffc624e09306694b…`（12063 B） | 接入基线一致 |
| 现役 compose | `233ca922889b739276219b29b1b5e4083a2a84991b704050292316a55c06a4c2`（10525 B） | 接入基线一致 |
| 容器是否已存在音乐模块 | `ls /opt/xiaozhi-esp32-server/patches/aitoy_music_route.py` → No such file | 线上此前**没有**音乐模块（回滚口径见 §7） |

## 2. 最小接入 diff（3 处改动，逐字节双向验证）

| 文件 | 动作 | 现 sha256 / 字节 | 新 sha256 / 字节 |
| --- | --- | --- | --- |
| `patches/aitoy_music_route.py` | **新增**（第五轮冻结候选原样） | —（线上不存在） | `2754affa661b14738a861caebe2eb61e6b1b4d36ec290edadcc11b10753ea5ba` / 95274 |
| `patches/receiveAudioHandle.py` | +import 块（第 47 行后）+ 调用（第 171 行后） | `ffc624e09306694b…` / 12063 | `456525401cbd93b65b42c81137408b342f9bd15b4ceb2074e75117e96a42d807` / 12545 |
| `docker-compose.cloud.yml` | +6 条 env +1 条挂载 + 头注释 [15] | `233ca92288…` / 10525 | `776bb67688f25ba46c2cdebc1cd5d00c275dcc1cd13c84876af86ef98081bc71` / 11583 |

diff 文件（`a/`、`b/` 前缀，可直接 `patch -p1` 于 `/opt/xiaozhi`）：

| diff | 字节 | 行 | hunk | sha256 |
| --- | --- | --- | --- | --- |
| hook_receiveAudioHandle_music.diff | 955 | 27 | 2 | `49364d01478bc227cea16781296647e114566749400c0b347dc7f032b6f16deb` |
| compose_music_mount.diff | 2135 | 35 | 3 | `6cdf5f0727c0c94fb06929f705717730328a09a6f8e6ebf28411e3bc89910d91` |

验证输出（`_mk_prep.py`）：`HOOK_FORWARD_IDENTICAL=True`、`COMPOSE_FORWARD_IDENTICAL=True`、`HOOK_REVERSE_IDENTICAL=True`、`COMPOSE_REVERSE_IDENTICAL=True` ⇒ 原文件 + diff = 候选、候选 + 反向 diff = 原文件，**无第三方工具依赖**（本机 git apply 在这个仓库里是空操作，不作证据）。

新增的 6 条 env（写入 compose 的 `environment:` 块，紧随 `AITOY_NEWS_AGENT`）：

```yaml
      - AITOY_MUSIC=${AITOY_MUSIC:-0}
      - AITOY_MUSIC_AGENT=${AITOY_MUSIC_AGENT:-ag_rabbit_r26_zh}
      - AITOY_MUSIC_LICENSE_ALLOW=${AITOY_MUSIC_LICENSE_ALLOW:-by,by-sa}
      - AITOY_MUSIC_LEDGER=${AITOY_MUSIC_LEDGER:-/opt/xiaozhi-esp32-server/data/aitoy_music_ledger.jsonl}
      - AITOY_MUSIC_DIR=${AITOY_MUSIC_DIR:-/opt/xiaozhi-esp32-server/data/aitoy_music}
      - AITOY_JAMENDO_CLIENT_ID=${AITOY_JAMENDO_CLIENT_ID:-}
```

新增挂载（紧随 `aitoy_news.py` 挂载行）：

```yaml
      - ./patches/aitoy_music_route.py:/opt/xiaozhi-esp32-server/patches/aitoy_music_route.py:ro
```

hook 两处（与现役 local_route / news / city_weather 三块**同构**，仍是「缺失/异常一律降级为空操作」）：

```python
# AITOY 2026-10-15 候选：在线音乐点播路由（默认关闭；缺失/异常一律降级为空操作）
try:
    from patches.aitoy_music_route import route_music_command as _aitoy_music_route
except Exception:  # noqa: BLE001
    async def _aitoy_music_route(conn, text):
        return False
```

```python
    # AITOY 2026-10-15 候选：在线音乐点播（命中即本模块播报，不再进意图分析/聊天）
    if await _aitoy_music_route(conn, actual_text):
        return
```

调用点顺序：灯控 → 本地工具 → 新闻 → 天气 → **音乐** → 意图分析。音乐排在最后，前四项的既有行为一字未动。

## 3. 开关、许可与凭据

| 键 | 部署值 | 说明 |
| --- | --- | --- |
| `AITOY_MUSIC` | `0`（默认，不写 .env 即视为关） | 只有设为 `1` 并 `--force-recreate` 才生效 |
| `AITOY_MUSIC_AGENT` | `ag_rabbit_r26_zh` | 只对 63:d4 的中文兔子生效（模块内另有 MAC 白名单，双保险） |
| `AITOY_MUSIC_LICENSE_ALLOW` | `by,by-sa` | 明确白名单，不用「空表 = 不过滤」的默认 |
| `AITOY_MUSIC_RANDOM_SEED` | **不设** | 线上保持真随机 |
| `AITOY_JAMENDO_CLIENT_ID` | 私密写入 `/opt/xiaozhi/.env` | 不写进 compose、不打印、不进日志；当前 .env（600 root，8 键）里**没有**该键 |

- 凭据来源：本机 `C:\Users\26922\.aitoy-secrets\jamendo.json` 只取 client_id，经 ssh 标准输入直接写远端，`_install_jamendo_secret.sh` 只回显**长度**。
- 台账：容器 `/opt/xiaozhi-esp32-server/data/aitoy_music_ledger.jsonl`（宿主 `/opt/xiaozhi/data/aitoy_music_ledger.jsonl`）；音频临时目录 `data/aitoy_music`（交付后即删，取消/失败也会清）。

## 4. 容器内干跑探针（只读临时件；证据 evidence/dryrun-container-20261015.txt）

做法：候选三件 scp 到宿主 `/tmp/_musicprep/` → `docker cp` 到容器 `/tmp/_musicprep/`（**不是**现役路径）→ 容器内 `py_compile` + 探针脚本。全程零网络、零服务动作、不改 env、不碰 `/opt/xiaozhi/patches`。

| 检查 | 结果 |
| --- | --- |
| 候选 hook `py_compile` / 候选模块 `py_compile` | HOOK_PYCOMPILE_EXIT=0、MODULE_PYCOMPILE_EXIT=0 |
| 候选 compose YAML 解析（容器内 PyYAML） | YAML_OK True，services 4、env 20 行、volumes 27 行 |
| 音乐 env 与挂载是否就位 | MUSIC_ENV 6 条、MUSIC_MOUNT 1 条（内容同 §2） |
| 模块在容器内可导入（真实 core.* 依赖） | MODULE_IMPORT_OK True；`from patches.aitoy_music_route import route_music_command` 可用 |
| hook 的 import 块 / 调用块原文执行 | HOOK_IMPORT_BLOCK_OK True、HOOK_CALL_BLOCK_OK True、call_after_city_weather True |
| 默认关闭安全（AITOY_MUSIC 未设） | ENABLED_DEFAULT False、CLIENT_NONE None、LICENSE_EMPTY [] |
| 置 1 后（探针内临时 env，不影响服务） | ENABLED_ON True、CLIENT_SET True(len 8)、LICENSE_LIST ['by','by-sa'] |
| 五句解析（纯 parse，零 HTTP） | 我想听点歌 / 播放音乐 / 放首歌吧 → kind=play；停止播放 → stop；下一首 → next |
| 生效参数 | STRICT_DOWNLOAD False、MAX_SECONDS 30.0、PAGE_LIMIT 20、MAX_PROBE 3、CEILING 2000 |
| 现役未变 | 宿主+容器 hook 仍 `ffc624e0…`、compose 仍 `233ca92288…`、容器 patches 内无 aitoy_music_route.py |

## 5. 部署步骤（**待放行才执行**；脚本已备：`_deploy_music_r5.sh`、_install_jamendo_secret.sh`）

阶段 A（只挂载、仍关闭；行为零变化）

> 脚本自带**硬闸**：三件候选 sha 与准备单不一致即 `GATE_FAIL` 退出（防止 /tmp 里的旧文件被误装）。三件候选与三个脚本已放到远端 `/tmp/_musicprep/`，`bash -n` 与 `py_compile` 全绿（_remote_check.sh 输出见证据）。

1. 备份：hook、compose、.env 三件 → `/opt/xiaozhi/backup/music-r5-<时间戳>/`，并写 `BACKUP-SHA256.txt`。
2. 安装三件：模块（新增）、hook（候选）、compose（候选），均 root:root 644。
3. 语法门：`docker compose -f docker-compose.cloud.yml config -q` ⇒ 期望 CONFIG_OK。
4. 只重建语音容器：`up -d --force-recreate --no-deps xiaozhi-esp32-server`（web/db/redis 不动）。
5. 复核：容器 healthy、healthz 8000/8002 = 200、日志无 Traceback；`env | grep AITOY_MUSIC` ⇒ 应为 `AITOY_MUSIC=0`（关闭态）。
6. 回归抽查（1-2 句）：新闻、天气、灯控仍正常；说「我想听点歌」→ **不应**命中（模块未启用）。

阶段 B（启用试听）

7. 私密写入 client_id：`_install_jamendo_secret.sh`（stdin 传入，只回显长度）。
8. .env 加 `AITOY_MUSIC=1`（若已有该键则改写），再次 `--force-recreate --no-deps` 语音容器。
9. 确认 `env | grep AITOY_MUSIC` ⇒ `AITOY_MUSIC=1`；`grep -c jamendo` 不看值、只看是否存在。

## 6. 30 秒试听（用户配合；部署后单独给操作单）

| 步 | 用户说 | 期望 |
| --- | --- | --- |
| 1 | 「我想听点歌」 | 中文兔子先短引导，随后 **≤30 秒**真实音乐（FILE 投递，不占 150 字） |
| 2 | 「下一首」 | 换一首（避开最近 5 首），仍是 ≤30 秒 |
| 3 | 「停止播放」 | 立即停声，之后正常对话不受影响 |
| 4 | 随便聊一句 | 对话恢复，无残留音乐进程/临时文件 |

现场核对：宿主 `/opt/xiaozhi/data/aitoy_music_ledger.jsonl` 每行含许可 id/作者/来源 URL、sampling 里 `range_basis`、`note`（含「不是全库均匀随机」）；`data/aitoy_music` 内不应留 mp3/wav；`ps` 无 ffmpeg 残留。

## 7. 回滚

| 场景 | 动作 |
| --- | --- |
| 只想闭嘴（保留改动） | .env 里 `AITOY_MUSIC=0`（或删该键）→ `--force-recreate --no-deps` 语音容器 |
| 完全回滚到部署前 | `_rollback_music_r5.sh <备份目录>`：还原 hook / compose / .env，删除 `patches/aitoy_music_route.py`，重建语音容器 |

**注意**：回滚**不是**把 `aitoy_music_route.py.PREV`（第四轮前合成基线）放回去——线上此前根本没有音乐模块，PREV 只是审阅对照物。

## 8. 仍未验收 / 明确边界

1. 真机 30 秒出声、换曲、停止、恢复对话**未测**（本次只做了容器内干跑探针）。
2. 干跑探针**零网络**：Jamendo 真实响应的字段（audiodownload/许可）仍以第一首歌的台账为准。
3. 真机同一秒两条音乐指令的竞态**未实测**（离线复现脚本 + R4-5 已在候选包里双向验证）。
4. 新闻第五轮尚未到齐（子代理在跑）；天气第五轮候选已备好但未部署——两者都不在本单范围内。
5. 本单未触碰：现役新闻 `74a58446…`、天气 `d29a05b5…`、灯控 `8f6be13e…`、ASR、录音关闭态、caps/绑定。