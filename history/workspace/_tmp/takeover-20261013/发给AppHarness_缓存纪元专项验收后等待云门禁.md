# App缓存纪元专项验收认可，保留候选等待云联调

Codex已独立跑test/chat_cache_epoch_test.dart：8/8 All tests passed，exit0。opaque优先、unknown不读写、同设备纪元更换/同epoch换语言、跨用户、403撤旧内容与迟到rebind响应方向认可。

当前不需要重复改音频/目录/安装包来展示设备；继续与主线fixture v2同步和实际boundSince/bindingEpoch字段核对。客户端按UTC毫秒派生键不能消除服务器秒精度碰撞，只是按服务器给的精度使用；真实同秒重绑若不能区分，云必须用有依据的唯一绑定标识/版本或fail-closed，不能将测试里发现碰撞叫已解决。

动态分页“失败/403保留已有内容”与当前缓存收口规则冲突时，以撤回不再授权内容为准；普通暂时网络错且同owner/epoch可保留合法内容，不能混同。等云package与隔离HTTP门禁通过，再一次构建最新debug同步手机，当前已装包229的结果不冒充最新258代码真机通过。

现在主线优先真机音乐长等待取证，不让App临时切设备绑定/生产数据来造Q2通过。候选和证据保留，不commit/push/release。
