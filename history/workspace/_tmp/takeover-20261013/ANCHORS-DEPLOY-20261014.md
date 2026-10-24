# 部署锚点记录（2026-10-14 晚，机器狗「小星」人设接入后）

记录人：音乐 R12 候选支线（只读核对，未改任何生产文件）。供**主线 / App / 机器狗支线**共同引用。

## 1. compose 锚点已授权变更（唯一一条）

| 项 | 值 |
| --- | --- |
| 文件 | /opt/xiaozhi/docker-compose.cloud.yml |
| 旧锚点（已核） | 776bb67688f25ba46c2cdebc1cd5d00c275dcc1cd13c84876af86ef98081bc71 |
| 新锚点（当前实测） | 6dfc590fd85da2651152cf56c98b60018d06f231d42bc297a2051a36ef0b85a7 |
| 变更内容 | 仅新增 1 行只读挂载（第 86 行）：`- ./patches/dog_r1_edge.py:/opt/xiaozhi-esp32-server/core/providers/tts/dog_r1_edge.py:ro` |
| 实测方式 | `sha256sum /opt/xiaozhi/docker-compose.cloud.yml` + `grep -n dog_r1_edge`（本机 SSH 只读） |
| 本地证据 | dog-xiaoxing-demo/cloud-install-report.json（compose_before_sha256 / compose_after_sha256 与实测一致） |

**后续音乐部署规则（用户明确授权口径）**：若部署硬闸校验 compose 旧 SHA，先把失败对照到「仅这一条已授权变更」，再把**已核锚点更新为 6dfc59…**；**不得放宽其它任何检查**（模块 SHA、hook SHA、env SHA、备份、回滚、caps、gain 0.25、音量、ASR/阈值、绑定、录音一律照旧）。若 compose 除这一条以外再变，停止并重新核对。

## 2. 机器狗支线锚点（Codex 已执行，本支线不重复创建）

- provider：host /opt/xiaozhi/patches/dog_r1_edge.py = `765847213808bc88855f493ee04a870baf7840e70443ad872127299f22982863`（638 B）；容器 /opt/xiaozhi-esp32-server/core/providers/tts/dog_r1_edge.py 同一 SHA（实测一致）。下一次正常重建由新挂载提供，**不需要为它重建**。
- agent / model / voice：ag_dog_xiaoxing_zh（TTS_DogR1Edge_zh / TTS_DogR1Voice_zh，zh-CN-YunxiaNeural +6%/+0Hz）、ag_dog_xiaoxing_en（TTS_DogR1Edge_en / TTS_DogR1Voice_en，en-US-AnaNeural +8%/−20Hz）；名字「小星 / Little Star」。
- 报告：C:/AITOY/_tmp/takeover-20261013/dog-xiaoxing-demo/cloud-install-report.json（status=DOG_XIAOXING_CLOUD_READY，`voice_container_unchanged=true`，`pre_existing_rows_and_bindings_unchanged=true`，`real_tts_called=false`，`bound_device=null`）。
- 唯一备份：/opt/xiaozhi/backup/dog-xiaoxing-20261014-232450/（root 0700，ecs-user 不可读内容——只确认存在）。
- **未验证**：尚未真合成 / 真机试听，不标通过；目标 ESP/机器狗板 MAC 未读，绑定未做；固件与语音动作协议未接通，不得宣称「现在可以动」。

## 2b. 机器狗接板/烧录前置（支线口径，未执行）

- 先读目标**端口、板型、MAC**（当前 `bound_device=null`，尚未读取）。
- 使用**独立「小星」唤醒资源**与**无触摸配置**。
- **不复用**兔子名/绑定，也**不复用桌面旧的 t 键动作码**。
- 固件与语音动作协议未接通前，不得宣称「现在可以动」。

## 3. App / 后续接入项（不立即改源码或装包）

- 两个 dog agent 记为**独立产品**后续接入项：不代替玩偶 177 登记，不猜 14 个候选 SKU。
- 西语未上线：待音色与正常流程验收后再接。

## 4. 音乐支线不受影响

- 生产音乐模块仍 `f05d730097e31e471b52d2bef91f9df8af88d6be85a62f5c210726384ee749e0`，gain 0.25 与其它音量未动；音乐 R12 候选（SHA 97a133e6…）继续验证，不因暂不展示而算完成。
