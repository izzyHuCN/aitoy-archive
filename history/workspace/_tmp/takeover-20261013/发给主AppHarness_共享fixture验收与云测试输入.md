# 共享fixture已核对：App合同阶段收口，转云构建/HTTP验证

Codex已读唯一fixture并独立跑device_contract_fixture_test：15/15、exit0。Paged解析limit改动符合契约，14案例作为App与云测试共同输入。

统一文件：C:\AITOY\app\云侧契约候选_设备归属_20261014_fixtures.json（schema aitoy-device-contract-fixtures/v1）。不得两线各自复制一份后悄悄改字段/路由；需要修改先升schema/版本并同步两边。

主线云候选按同文件验证mine、设备分页消息、session接口、memory明确未实现、owner/epoch fail-closed及HTTP200业务码。不因fixture当前PASS就宣称真实隔离已通过；现役端点还未上线，仍需真实Maven构建及隔离DB两用户HTTP测试，候选先不部署。

分页还需真实场景验证：新消息到达期间加载较早页、同createdAt不同id、重复页/空尾页、重新绑定期间读取。静态两页fixture不证明动态分页“不重不漏”；必要时用快照边界/游标设计统一契约，再改fixture，不能靠本地排序或丢重复掩盖漏记录。

boundSince客户端目前主要用于显示当前绑定起点与缓存失效；安全核心必须后端owner＋mac＋绑定纪元过滤，不拿客户端检查替代。服务器NULL纪元返回403由App如实处理，不宣称该保护已在线实现。缓存隔离也按账号/设备/绑定纪元继续核对。

App这轮不用再安装手机包、重新登录或拿旧接口填设备；保留默认notProvisioned正确状态。等云门禁通过、候选部署放行后，再构建含最新模型解析的debug包联调真实详情。三语主线、音乐控制任务继续各自执行，不改绑定/数据库来造测试成功。
