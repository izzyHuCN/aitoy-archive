# compose 第 5 行旧注释清理（批次 A，2026-10-13）

## 一句话
线上 `/opt/xiaozhi/docker-compose.cloud.yml` 第 5 行的 `[1]` 差异说明与现状相反（写着「删除 ./patches/aitoy_lighting.py 挂载 —— 范围铁律：灯圈实验不随本次推广」，而该挂载自 2026-10-12 灯光批次起**已经在位**）。本批次只改这一行注释：未改任何配置语义、未重建容器、未重启服务。

## 变更
- 位置：`/opt/xiaozhi/docker-compose.cloud.yml` 第 5 行（`[N]` 差异清单第 1 条）
- 旧：`#   [1] 删除 ./patches/aitoy_lighting.py 挂载 —— 范围铁律：灯圈实验不随本次推广`
- 新：`#   [1] aitoy_lighting.py 已随 2026-10-12 灯光批次挂载（见下方第 56 行挂载行）—— 原「删除该挂载 / 不随本次推广」条款作废（2026-10-13 批次 A 注释清理）`
- 文件哈希：before `40c6814d22039753e68daf944738f13f94d5e462178d0ea87dff47b56e040c88`（9,163 B）→ after `c6c23a62d99dcdd23f4c87e9f1299335c07f659942c67abdc3685358ceaaacfb`（9,259 B）
- 备份（改前原样）：`/opt/xiaozhi/backup/compose-20261013-1230/docker-compose.cloud.yml.before`，与本地 `docker-compose.cloud.yml.before` 逐字节相同
- 改动方式：`tools/compose-line5-edit.py`（整文本替换 + 断言旧句在文件中**恰好出现 1 次**，否则 exit 2 且不落盘）

## 无副作用证明（关键）
```
cd /opt/xiaozhi && sudo docker compose -f docker-compose.cloud.yml config
```
- 渲染结果 before/after **均 297 行**，sha256 同为 `f25b8d5f546271134d46a7c9abc6cc4032fdcb4e702812636141fe6446045d0e` ⇒ `cmp -s` 判定 `RENDERED_IDENTICAL`
- `config --quiet` exit 0（唯一输出是 `version` 属性过时的 warning，与本次改动无关）
- 结论：**纯注释改动，渲染产物逐字节相同 ⇒ 无需重建容器**；执行时容器仍是 11:29:58 起的同一个（Up / healthy）
- 渲染文本**不入库**：`docker compose config` 会输出 env 插值后的值（可能含密钥），故归档只保留前后渲染哈希与 `cmp` 结论，不留渲染文件

## 复现 / 回滚
1. 备份：`sudo cp docker-compose.cloud.yml <备份目录>/docker-compose.cloud.yml.before`
2. 渲染对照：`sudo docker compose -f docker-compose.cloud.yml config > /tmp/r1.yml`（改前）…
3. 改动：`sudo python3 tools/compose-line5-edit.py`
4. 校验：再次渲染 → `cmp` 必须相同；`config --quiet` 必须 exit 0
5. 回滚：`sudo cp <备份>/docker-compose.cloud.yml.before /opt/xiaozhi/docker-compose.cloud.yml`（注释改动，无需重启容器）

## 归档文件
- `docker-compose.cloud.yml.before` / `docker-compose.cloud.yml.after`
- `0001-compose-line5-comment.diff`（unified，`diff -u` 生成）
- `tools/compose-line5-edit.py`（改动脚本本体）
- `SHA256SUMS.txt`
