# App地址候选已验收，继续debug接入准备

Codex独立读api_address.dart与release_preflight，flutter analyze --no-pub退出0；flutter test --no-pub顺序复跑175/175。check_products_sync.py两份JSON与29图片一致。用https://api.example.com/xiaozhi只跑release_preflight校验（未加-Build、零release包），20地址测试通过，exit0。

Codex在tool/release_preflight.ps1把Invoke-Expression $buildCmd改成结构化调用：
& $Flutter build apk --release "--dart-define=$defineKey=$value"
保留$buildCmd仅作显示。请保留此一行改动，重生成候选diff和对应证据，不还原到字符串执行。示例域名仅语法/门禁单测，不是实际生产地址，不提交到构建配置/用户App。

三件待办的处理：
1. 现在无需用户给真实域名，不阻塞debug与手机；正式release前再确定真实HTTPS端点，验证DNS/证书/登录/API连通后才发布。门禁语法通过不证明服务存在。
2. 177线上存在性/语言和设备用户映射已有主线只读核验任务，继续收结果，cloud_via=guess不能改confirmed直到证据到。
3. 14新增商品的销售状态继续pending，不要求用户现在逐个拍板，也不阻塞全部177角色登记和真实设备显示；15基础角色保留兼容，不新增商品卡。

接下来优先/device/mine＋设备级history/memory契约对接与真实手机debug走查。无手机继续接口候选及能力禁用态；不扩177并发查bind，不切绑定，不猜AI键码，不触发板子运动或收费总结，不清数据/卸载。先不commit/push/release，保留本批真实工作树与差异说明。
