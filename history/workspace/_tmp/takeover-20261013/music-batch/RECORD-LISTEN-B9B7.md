# RECORD-LISTEN-B9B7 —— 统一部署后的集中真机试听记录表（窗口内填空）

配套：`DEPLOY-B9B7.md` §6（本表与之逐条对应）、`OPERATE-B6.md` §1 九条（明细）、
`LISTEN-KIT-B9B7.md`（云侧只读取证怎么跑：日志标记表 / 台账字段 / 应有话术）、
`evidence/deploy-b7/LISTEN-RECORD-TEMPLATE.md`（格式来源）。
本表只记录**设备端听到/看到的现象**；云侧证据只到 WS 发送（板端何时出声由本表回答）。
（2026-10-16 03:55 CST 校订：§4「只退路由」原写「删 compose 两条 core mount 行」= 方向写反，已改为「直接 `rollback`」并补「只退 B9 核心」的正确命令；同处 `DEPLOY-B9B7.md` §5 一并改正。）

## §0 元信息（必填）

| 项 | 值 |
| --- | --- |
| 日期 / 时段 | |
| 记录人 | |
| 设备 MAC（实测） | 期望 `d0:cf:13:31:63:d4` —— |
| 固件版本 / APP 版本 | |
| 部署命令与结果 | `sudo -n bash /tmp/final-deploy/_host_final_deploy.sh apply` → 是否见到 `FINAL_DEPLOY_OK`： |
| 部署后复核 | `sudo -n bash /tmp/final-deploy/_host_post_deploy_check.sh --expect-deployed` → 是否见到 `POSTDEPLOY_OK verdict=DEPLOYED_B9B7`： |
| 云侧取证（⑧ 条） | 试听前 `sudo -n bash /tmp/final-deploy/_host_listen_evidence.sh mark before`；每首歌前 `… mark <label>`；听完 `… snap after` 与 `… report before after`（标记判读见 `LISTEN-KIT-B9B7.md` §5）： |

## §1 OPERATE-B6 九条（原单，逐条填）

| # | 怎么做（简） | 预期 / 判定线 | 实测（秒数或现象） | 结论 |
| --- | --- | --- | --- | --- |
| ① | 首次点一首歌 | 正常起播、曲目对得上 | | |
| ② | 紧接着说「再放一首」 | 第二首必须出声（对照：修前实测 85.02 s 才出声） | | |
| ③ | 让一整首自然放完 | 自然结束、不早断、不无限拖尾 | | |
| ④ | 播放中说「暂停」→「继续」 | 停在中途、从停处续上（同曲） | | |
| ⑤ | 连换两首 →「停止播放」→ 聊天 | 停止彻底、随后聊天不被音乐插话 | | |
| ⑥ | 至少 5 种风格各点一次 | 不得空头承诺（说放就放出声） | | |
| ⑦ | 抄录实际话术 | 与设计文案一致、无承诺型措辞 | | |
| ⑧ | 云侧只读对账 | 台账/日志能对上点过的曲目 | | |
| ⑨ | 播放中口令三连（暂停/继续/停止） | 三句都被正确识别、互不串 | | |

## §2 本次增补（B9 三条 + 断连回归；B7 三条）

| # | 怎么做 | 预期 / 判定线 | 实测 | 结论 |
| --- | --- | --- | --- | --- |
| B9-1 | 放一首 → 说「换一首」 | 引导语**亚秒级**出声（修复前实测 9.095 s 才被播放线程取走） | 说完 → 引导语首帧：____ s | |
| B9-2 | 换曲瞬间听旧曲 | 旧曲立即停；残留 ≤ 3.6 s（60 帧）属容差 | 是否听到旧曲拖尾/串音： | |
| B9-3 | 引导语之后听新曲 | 新曲首帧 1 s 量级出现，不排旧队列后面 | 引导语 → 新曲首帧：____ s | |
| B9-4 | 连续三轮普通问答（不点歌）+ 一次打断后重说 | 无卡死、无重复尾音、无静默；打断后立即恢复 | 每轮时延与异常： | |
| B7-1 | 播放中「暂停」→「继续」 | 停在原处续播、**不重选歌** | 是否同曲续播 / 听感位置 / 文案： | |
| B7-2 | 显式宾语「停止播放」/ `stop playing` / `para la musica` | 彻底停止并**丢弃**续播点 | 之后说「继续放」的反馈： | |
| B7-3 | 放着音乐聊「这首歌叫什么名字」/「我们继续刚才的话题」/「先别停」 | 三句都**不许**被当口令 | 是否被劫持： | |

## §3 失败交付（任何一条不符时逐格填写）

| 项 | 内容 |
| --- | --- |
| 设备现象（听到/看到什么） | |
| 云侧日志行（含时间戳，原文粘贴） | |
| 你实际说的原话 | |
| 建议动作（保留观察 / 复现 / 回滚） | |

## §4 结论与回滚

- 全部通过 → 结论 **PASS**：部署保留；把本表 + `apply` 输出 + 复核输出一起归档。
- 出现「播放卡死 / 串音 / 无声 / 引导语仍被旧队列挡住」类严重现象 → 立即执行：

```bash
sudo -n bash /tmp/final-deploy/_host_final_deploy.sh rollback
```

  期望 `ROLLBACK_OK`（约 30–60 s，整批回到窗口前状态：B9 核心两件 + R12-FINAL 路由），随后按 §3 交付失败证据。
- 只退路由、保留 B9 核心：直接跑上面那条 `rollback`（本批 `apply` 只换路由件，B9 核心两件与线上同 sha）——**不是**删 compose 的 core mount 行（那是退 B9 核心，方向相反）。
- 只退 B9 核心两件（保留路由，比窗口更早一档）：删 compose 里 `./patches/sendAudioHandle.py:…` 与 `./patches/audioRateController.py:…` 两条 core mount 行，再 `sudo -n docker compose -f /opt/xiaozhi/docker-compose.cloud.yml up -d --force-recreate --no-deps xiaozhi-esp32-server`（必须 `--force-recreate`，否则容器不重建）。详见 `music-batch/DEPLOY-B9B7.md` §5。
