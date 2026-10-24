# 真机当前仍是旧包：先重构建最新候选，再一次保留数据安装

Codex现在只读实测手机仍device c7af3495，已装App lastUpdateTime=2026-10-05 12:57:59。
现有build/app/outputs/flutter-apk/app-debug.apk为190836277B、2026-10-14 16:55:29；但settings_page.dart更新于17:01:33、api_client.dart更新于17:15:11。因此这份APK没有包含D9/D10全部最新修复，不能再拿它安装后宣称229项代码对应真机通过。

1. 先冻结当前待验App代码快照，最新analyze/test通过后重新flutter build apk --debug（不开legacy兼容），记录源快照/构建时间/SHA/package/签名。不得改依赖或出release。
2. 同事用户已知vivo需要点安装确认。只触发一次adb -s c7af3495 install -r最新包，告知用户保持解锁并点“继续安装/允许”；系统确认只能由用户完成，失败保留结果，不后台无限重复。用户未点且失败时等待，不卸载/清数据/换包名。
3. 安装成功判据必须有Success与lastUpdateTime更新、firstInstallTime和原登录仍保留，不能用“包名/版本号都是0.1.0”替代。这版与旧版versionCode相同，版本字符串不能证明升级。
4. 正常设置流程核对有效地址：用户自定义/旧localDocker偏好可能覆盖新的debug默认，不能仅凭新包代码推断手机已用路B。保留登录token，读取设置页所显示地址；若仍是旧127.0.0.1联调配置，经正常UI改到http://8.138.210.26/xiaozhi并记录前后，不dump或删除全部prefs/secure storage。
5. 验新包启动/登录保留、路B设置、西语语言摘要正确、mine未上线的notProvisioned与HTTP200业务错误分类、未实现Q2禁用与零旧路径。云未部署就如实未开通，不用旧接口强行让它显示数据。

事实订正后旧包设备为空不能简单解释为“agent挂系统账号”。旧127.0.0.1且无有效adb reverse时是网络原因；必须有请求/响应证据才能判权限或设备确实为空。source/media/UI缓存隔离最新测试通过仍只记候选，不替代真机。

本轮App Harness独占手机UI/安装，Codex只读取证，COM10与主线不动。用户只需系统安装确认，不索要密码/验证码或清设备数据。
