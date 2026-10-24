# App真机请求级验收认可；Q2端点必须现在统一

Codex已读仓库外app_r9_20261014/requests.log，带登录请求GET /xiaozhi/device/mine?page=1&limit=50为HTTP200 body404，无凭据同路由body401，pub-config body0。该窗口零agent/list与device/bind，地址/代理已恢复。收口为“有效登录＋默认不开legacy＋mine未上线正确提示”，不再要求用户重复相同手机测试；不代表Q2或多用户真实隔离通过。

## 实际路径不一致

App ApiClient.fetchDeviceChatHistory实际请求：
GET /device/{mac}/chat-history?page=1&limit=50
App fetchDeviceMemory实际请求GET /device/{mac}/memory。

云候选v2当前只有GET /device/{mac}/sessions、GET /device/{mac}/chat-history/{sessionId}，没有前述分页消息路由。不能先上mine就声称详情能接通，更不能将一个双方写错的路径当有意“功能未开”。

统一方向：云候选补设备级分页消息GET /device/{mac}/chat-history，与现有App DeviceHistoryPage解析对齐；可保留sessions及session详情用于网页/会话视图，不修改老agent路径去假接通。设备memory一期仍明确未实现（body404/501），不返回agent共享summary。

接口数据形状直接以App当前DeviceHistoryPage及Paged解析字段核对，写唯一JSON示例（列表字段、total/page/limit、消息id/角色/正文/createdAt/sessionId/原agent语言、boundSince），两线各自mock和真实隔离HTTP用同一fixture。不能拿session总数当消息total。按时间＋ID稳定排序，App较早页合并按id去重；空页与未实现分开。

云必须当前token owner＋mac＋有效绑定纪元同时过滤，null纪元fail-closed，非自己/不存在body403；404/501只给未上线能力，401鉴权失效。保持Maven完整构建及隔离DB两用户HTTP门禁，现候选不部署、不改生产DB、历史或绑定。读取owner快照/绑定变化、同秒纪元等按上一审查单继续闭环。

App线只需对齐契约/fixture及必要容错，不再为了这个问题重装/清数据/开legacy。设备详情notProvisioned、forbidden、sessionExpired和无AI agent维度分别记录，手机这轮无需新动作。新接口上线验收后才做真实设备历史与记忆页，不能借假数据/旧路由显示成功。

主线音乐最新round11候选仍按“两处必须收口”单修（全错误分类与续播回复作废旧流），此App接口工作与音乐分开，不占COM10、不在当前会话里重建。
