# 云候选v2：方向认可，但尚不能部署；同步订正App事实

Codex已读附件早期v1及当前v2真实7文件，v1被替代，后续只用v2。音乐round10已上线，先单首真机体验；Q1/Q2不混入voice重建。

## 1. 现役事实订正（两线都同步）

现役DeviceController.getUserDevices取SecurityUser并传user.getId；DeviceService.getUserDeviceList按用户筛选。此前App及Codex依据旧文档说GET /device/bind/{agentId}不按用户过滤，这个结论撤回。把代码注释、日志与最新审计订正；历史材料保留但注明已更正。不要继续说“90请求本身等于跨用户设备泄露”。
mine仍必要：统一取当前用户设备、减少90请求、未知商品和空agent设备可见、分页。正式默认不回落的既定策略保留，是确定性接入策略，不把安全前提写错。
B5 owner缺失/agent单值summaryMemory与仅一个超管账号是另一组事实；“当前仅一个账号无法证明多用户运行时隔离”与“代码缺特定owner检查”分开，不因单账号就断言所有端点都没过滤。

## 2. 云v2不放行部署：需要真实构建与隔离环境HTTP

patch apply/正反字节一致可认可，但javac100个缺classpath错误不算编译成功。把候选放到对应基线完整Maven工程，用真实依赖编译；依赖缺失保留完整报错，别再次声称语法错误0就过门禁。可以下载官方依赖/源码并离线测试，不接付费接口，不改生产库/177agent或绑定。

在隔离测试DB与测试账号验证HTTP鉴权及查询结果，不借生产超管的成功响应当两用户证明；两用户同agent、同用户两设备、换语言、伪造mac/session、分页、agentnull、解绑重绑、缺绑定时间均有端到端断言。session集合、消息数量与时间字段实际反序列化都要检查；聚合MAX(created_at)返回的JDBC类型不能只凭强转LocalDateTime假定正确。

## 3. 绑定纪元边界

create_date作为当前绑定开始的证据有依据，可作为保守一期历史过滤，但不是完整长期owner模型。mine响应补boundSince（非新收费功能），App据此解释重绑后当前时间线起点；同用户解绑重绑同样从新纪元开始，与仅切语言历史连续不冲突。
当前.ge(boundSince != null,...)在null时会取消纪元限制，必须改为绑定纪元无法确定就不展示历史，不能fail-open。核对时间精度、同秒解绑重绑与旧session跨纪元、读取期间owner/绑定行变化；不能把controller先查owner＋下一条SQL只查mac/date描述为“所有user谓词都在同一SQL”。保证授权与绑定快照的一致性，必要时在查询加入当前绑定行存在性/ID/owner条件。

## 4. 记忆与回滚

一期设备memory保持明确未实现，不回落agent聚合。阶段二要同时改summary写入和模型注入读取，以user＋设备/绑定纪元归属；只新增App读取表但Python/Java继续注入agent共享summary并不收口。历史未知来源不猜mac/owner、不把聚合摘要随便复制给17台。
阶段二DDL是设计，不部署；回滚默认关新读写开关并保留新表/备份，不能将自动DROP TABLE作为常规回滚删掉新生成的用户记忆。是否移除表需另列保全/恢复方案。

## 5. HTTP200业务错误的App对接

云报告现役错误多为HTTP200＋body.code=401/403/404/501。App刚写的isSessionExpired/isForbidden目前仅判断HTTP statusCode，需要在API解包统一保留transport状态和业务code并分类，别让body403变网络失败或清token，别让body404绕过notProvisioned口径。只根据确认的业务错误语义映射，不把任意数字误当HTTP。
Q1/Q2 mock补HTTP200 body403不清token、body401失效、body404/501未开通、HTTP5xx不回落。正式详情Q2默认阻断共享旧路径/缓存的任务继续。

两线可以继续这些候选和编译测试，不等用户新拍板、不重启生产。177guess只读证据齐全再confirmed，14商品销售pending保留。
