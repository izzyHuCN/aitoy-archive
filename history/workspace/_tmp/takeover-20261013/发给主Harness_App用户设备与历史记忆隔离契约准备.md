# App线同步：现在准备用户设备及历史/记忆隔离候选

主线音乐加载/暂停开发仍按原顺序，App接口可先只读核对与候选设计，不在当前语音测试时重建服务、不改DB归属。

用户已要求App并行汇总玩偶177套与机器狗独立产品。App审计（app/跨侧接口清单_20261014.md）显示当前GET /device/bind/{agentId}取该agent全部设备，首页遍历90agent；详情B4/B5会话与B3 summaryMemory只有agent维度。多设备/多账号隔离尚未证实，不能仅凭App看到历史宣称已完成。

1. 只读核现役Java接口与SQL/登录授权过滤：ai_device.user_id、agent绑定、session/chat_history可用MAC/device/user字段、summaryMemory真正存储维度。报告现役实际与缺口，不输出密钥/完整prompt或用户聊天正文，不自动修数据。
2. 准备GET /device/mine或等效正式接口：从Bearer身份取user_id，不相信客户端传user_id；返回其真实设备MAC/id/agent语言/真实名称/可用产品映射/有依据的状态。目录未知设备仍返回，不能按当前90商品agent过滤而漏其它发布角色。
3. 同时拟定设备级sessions/history/memory读取契约与鉴权，优先“真实当前用户＋目标设备”，共享角色agent是人设模板不应混合多设备私有记忆。mac参数不能仅在App本地过滤，服务器必须校验所有权；session详情同样验证属于该设备与用户。
4. 只读核177发布agent列表与App差异表，cloud_via=guess核实后标confirmed；15基础与14新增SKU区分，不改177prompt或绑定。
5. 两用户两设备同agent、同用户两设备、换语言、未知商品目录、越权MAC/session、未开history/memory等场景离线验证。数据迁移如需先列方案/备份与影响，不清历史、不断用户会话。

交给App线字段/路由/错误语义与最小云候选diff；先不部署。此接口是最终多设备多账号汇总前置，现在准备，不等量产以后。所有工作通过用户转发，不指向旧JoPark环境、不偷开第三套云栈。
