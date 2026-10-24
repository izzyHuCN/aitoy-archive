# 交 Codex：测试板接入隔离实例（R47 / 方案 B）

时间：2026-10-16 11:23 CST  板：中文圣诞兔子，MAC d0:cf:13:31:63:d4，串口 COM10

## 你要做的事（仅此一项改动）
1. 先备份测试板当前配置（导出/截图/串口读回皆可），保留回滚能力。
2. 只改测试板的 OTA 接入地址为：http://8.138.210.26/iso/xiaozhi/ota/
   - 优先不改固件、不改生产绑定；若该地址在固件里是编译期默认值，请先报告，不要直接重烧。
3. 保留现有中文固件与人设，不重新烧人设。

## 预期结果（Harness 已公网实测）
- 板子 POST http://8.138.210.26/iso/xiaozhi/ota/ 会拿到：
  {"server_time":{…},"websocket":{"url":"ws://8.138.210.26/iso/xiaozhi/v1/","token":""}}
- 随后板子 WS 连到 ws://8.138.210.26/iso/xiaozhi/v1/（握手 101，已实测）。
- 全程只进隔离实例（四容器 xiaozhi-iso-*），不碰生产（xiaozhi-esp32-server 四容器未被重建，指纹未变）。

## 边界（本次授权范围）
- 不要修改生产 nginx 原路由、不要重建生产容器、不要用真实板 MAC 在生产跑点歌。
- Harness 不占用串口、不碰板子；板端只由你操作。

## 完成后请回报
- 板端被改的项（原名 -> 新值）、备份位置、板子是否已成功 OTA 并按预期连上隔离 WS（可看隔离侧 ai_device 记录与隔离 server 日志）。
- 回报后 Harness 开窗耳听验收：普通对话 / 首曲 / 连续第二曲 / 播放中唤醒 / 暂停·续播·换曲。

## 回滚（收窗时）
- nginx：宿主 sudo -n bash /tmp/iso-nginx-rollback.sh --yes（DRY-RUN 默认）
- 隔离栈：docker compose --project-directory /opt/xiaozhi-iso -p xiaozhi-iso -f /opt/xiaozhi-iso/docker-compose.iso.yml down
- 板端：恢复你备份的 OTA 地址。
