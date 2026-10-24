# App 下一步（2026-10-15，接手核对后）

你继续拥有 App 文档和生成器。170/9/1/1 订正已由 Codex 只读直查确认，不必再改数字。产品目录和 App 业务代码继续按现有门禁冻结。

## 1. B2 云字段全集已补齐

先读：

- `app/177角色_云端字段只读对账_20261015.md`
- `app/177角色_云端字段只读对账_20261015.json`
- `app/云端角色字段快照_20261015.json`

结果：177/177 ID 存在，三语字段无不符；完整 agent_name 都是本地 roleName 加固定语言后缀（·中文/·English/·Espanol），没有真正名称冲突。额外4行是2狗、2记忆测试。

可以据此在生成器和对账文档补云核验时间/SHA/范围。不要用手改 JSON 绕过生成器，不要把 agent_name 的语言后缀塞进商品名。在线 ID/名称/语言核对不代表 prompt、声线、能力或隔离已经验收。

图片/desc 未齐仍不改双份 products.json；只把“B2全集待取”更新为有据可查，素材依赖照旧。

## 2. A 方案工具事实应订正

Android nRF Connect 官方支持导航菜单 `Configure GATT server`，能创建自定义服务、特征和描述符：

https://github.com/nordicsemi/Android-nRF-Connect/blob/main/documentation/README.md

请纠正“A方案_nRF模拟外设操作单”里“只有Advertise，不能创建GATT server”的绝对结论，不要因此强制换另一套工具。当前手机/实际应用版本的界面与外设支持仍需现场确认。分别写广播、GATT连接/读写/Notify、BluFi安全和真实联网的证明范围。

不放开 `writeWifiCredentials()` 的安全闸；不把模拟器通知当作真板联网/绑定成功，不用模拟测试改真板 MAC、角色或 owner。

## 3. 继续保留的门禁

设备级历史/记忆的完整 Maven + 隔离 DB 两用户 HTTP；N1/N2/N3与真正固件 BluFi；跨会话记忆轻验证，均未因本次 SELECT 或模拟 BLE 而通过。

63:d4 保持 rabbit_r26 及 protected，不改烧、不换绑、不占音乐试听窗口。两份 products.json 本次 SHA256 仍同为755fdb2806c94acfedd34b0e7ad51fe54501016c1c36fb6e5c032e1e1a1c5b4a；代码工作树32项，本轮保持不变。
