# R12-FINAL 音乐模块 生产部署记录（2026-10-15 18:05，Asia/Shanghai）

授权：用户 m01351「R12-FINAL 的放行部署继续有效——按 DEPLOY-REVIEW-R12-FINAL.md §6 照常部署」
部署对象：`/opt/xiaozhi/patches/aitoy_music_route.py`（宿主=容器同路径，bind 挂载）
结果：**DEPLOY_RESULT=PASS**（脚本 `music-merge-final/tasks/_host_deploy_r12final.sh`，宿主日志 `/tmp/_mv11/music-r12-final-deploy.log`）

## 1. 部署前状态（只读复核，与本文件 §6 期望逐项一致）

| 项 | 值 |
| --- | --- |
| 宿主模块 | `f05d730097e31e471b52d2bef91f9df8af88d6be85a62f5c210726384ee749e0`（R11，134595 B） |
| hook `receiveAudioHandle.py` | `456525401cbd93b65b42c81137408b342f9bd15b4ceb2074e75117e96a42d807` |
| compose `docker-compose.cloud.yml` | `6dfc590fd85da2651152cf56c98b60018d06f231d42bc297a2051a36ef0b85a7` |
| 容器模块 | 同 `f05d7300…` |
| 容器状态 | healthy；healthz 8000/8002 = 200 / 200 |
| `env AITOY_MUSIC*` | 五键齐（=1 / ag_rabbit_r26_zh / DIR / LEDGER / LICENSE_ALLOW=by,by-sa） |
| 待装候选（宿主 /tmp/_mv11） | `96ddf454805e4e406795babcd2bc61e1d21db196040b1e77a62dc2a8122ef1df`，192341 B |

## 2. 备份（§6 步骤 1）

`/opt/xiaozhi/backup/music-r12-final-20261015-180547/`（root:root）：

```
f05d730097e31e471b52d2bef91f9df8af88d6be85a62f5c210726384ee749e0  aitoy_music_route.py   (134595 B)
456525401cbd93b65b42c81137408b342f9bd15b4ceb2074e75117e96a42d807  receiveAudioHandle.py  (12545 B)
6dfc590fd85da2651152cf56c98b60018d06f231d42bc297a2051a36ef0b85a7  docker-compose.cloud.yml (11679 B)
12bfa0fc78588568ebd8bdfb3e44191be8c3f7161504d61df3661ca38722dd4b  env.backup  (587 B, chmod 600)
```

## 3. 执行步骤与原始输出（§6 步骤 2–4）

- 装模块：`install -o root -g root -m 644` ← 候选，回读 `INSTALLED_SHA=96ddf454805e4e406795babcd2bc61e1d21db196040b1e77a62dc2a8122ef1df bytes=192341`；
- `docker compose -f /opt/xiaozhi/docker-compose.cloud.yml config -q` → `CONFIG_OK`（仅 `version` 属性过时 warning）；compose sha 复核仍 `6dfc590f…`；
- 只重建语音容器：`up -d --force-recreate --no-deps xiaozhi-esp32-server` → `RC_UP=0`（18:05:47 Recreate/Recreated/Starting/Started）。

## 4. 部署后复核（§6 步骤 5，全部通过）

| 复核项 | 结果 |
| --- | --- |
| 容器 | `healthy`（StartedAt 2026-10-15T10:05:49Z = 18:05:49+08，restarts=0） |
| healthz | 8000 = 200、8002 = 200 |
| 容器内模块 sha | `96ddf454805e4e406795babcd2bc61e1d21db196040b1e77a62dc2a8122ef1df`（192341 B，容器内 mtime 18:05） |
| `env AITOY_MUSIC*` | 五键**不变**（=1 / ag_rabbit_r26_zh / DIR / LEDGER / LICENSE_ALLOW=by,by-sa） |
| 日志 | `TRACEBACKS_10M=0`；`grep -iE 'traceback|error|exception'` 无输出 |
| 其它容器 | web 47 h、redis 4 天、db 4 天 —— 只有语音容器被重建 |
| 其它 patches | 未动（lighting 24030 10-14 23:12 / news 49304 10-14 11:02 / weather 48694 / local_route 22944 等时间戳原样） |
| 音乐数据 | `data/aitoy_music/` 无 mp3/wav（空目录）；`aitoy_music_ledger.jsonl` 9 行（部署时基线） |

启动期 `[aitoy]` 预导入与 mtrim/weather 注入日志正常，无 `[aitoy music]` 行（该模块只在点歌回合打日志，符合预期）。

## 5. 回滚（§5 第 2 档，一行命令口径）

```
sudo -n cp -p /opt/xiaozhi/backup/music-r12-final-20261015-180547/aitoy_music_route.py /opt/xiaozhi/patches/aitoy_music_route.py
sudo -n docker compose -f /opt/xiaozhi/docker-compose.cloud.yml up -d --force-recreate --no-deps xiaozhi-esp32-server
# 复核：宿主/容器模块 sha = f05d730097e31e471b52d2bef91f9df8af88d6be85a62f5c210726384ee749e0
```

只闭嘴档：`/opt/xiaozhi/.env` 置 `AITOY_MUSIC=0` + 重建同一容器（备份内含 env.backup）。

## 6. 口径

- 生效判定只到「模块已装、容器已重建、sha/healthz/env 复核一致」；**未做真机试听**（按 m01351 §3，试听后移到本批全部修复完成并验收后只做一次）；
- 本批新增修复（文案/风格校准/close 后下载/暂停续播/完整播放）将以**独立候选**推进，生产在本批验收前保持 `96ddf454`；
- 证据口径沿用「只到 WS 已发送」，不写「用户已听到」。
