# 修复候选④ 交付包（最小风险版 · 只改 config/manage_api_client.py）

> 口径（务必随包传递）：这是**机制级定位之后的最小风险缓解**，**不等于「内存问题已修复」**。
> trim（M_TRIM_THRESHOLD 定期 trim）是**缓解**，本补丁也是**缓解**；对外表述按「缓解」写。
> **纪律**：10 路预算化验收期间云端冻结，本包只在本机待命，验收全部结束后才部署。

## 1. 为什么改这里（机制级定位，均已实测）

| 证据 | 数值 |
| --- | --- |
| L2 原生分配探针（h1 冷启动 12 cycle） | inuse +47.90 MB，其中约 95% 落在 16 B–4 KB 小对象；折算 ≈0.76 MB/上下文 |
| 站点/栈差分（scripts/9k-site-top.sh、9l-stack-top.sh） | h1→h2 Δlive = +1,292,836 B / +4,915 块；**CRYPTO_malloc 99.6%、模块 100% libcrypto.so.3** |
| 全族调用栈 | CRYPTO_malloc → ASN1_item_d2i_ex/X509_new_ex → PEM_X509_INFO_read_bio_ex → X509_STORE_load_file_ex → SSL_CTX_load_verify_locations@libssl.so.3 → _ssl.cpython-310 → libpython3.10 |
| SSL 追踪（sitecustomize v4/v5） | 6 cycle 内 46 次 create_default_context（波次内 38 次）；40 个上下文存活（87%）；_async_clients 0→32 条且 4 个采样点纹丝不动；容器内实测每次 ≈964 KiB 原生活字节（certifi 160 张 CA） |
| 触发链①（每连接） | core/connection.py:929-933 run_in_executor(initialize_modules) → core/utils/llm.py:21 → core/providers/llm/openai/openai.py:111 openai.OpenAI(...) → httpx/_config.py:40 ssl.create_default_context(cafile=certifi.where()) |
| 触发链②（每断开） | core/connection.py:278 _save_and_close() 的两条守护线程各自 asyncio.new_event_loop() → config/manage_api_client.py:73/78 新建 httpx.AsyncClient（verify=True）并把客户端塞进**类级** cls._async_clients[id(loop)]，仅 safe_close():181-182 clear() |

⇒ 本补丁只处理**触发链②的类级字典 + 每客户端一个 SSLContext**（在本文件内可闭环、可一键回滚）。

## 2. 补丁做了什么（3 处，全在本文件）

1. **共享 SSLContext**：模块级 _shared_ssl_ctx + _shared_ssl_ctx_lock + _get_shared_ssl_context()（certifi.where()，惰性创建一次；任何异常回退到 verify=True 原行为）。
   _ensure_async_client() 把 kwargs 装进 dict，补丁开启时加 verify=共享上下文。效果：**每客户端一次 ≈964 KiB → 全进程一次**。
2. **类级字典不再只由 safe_close() 释放**：新增弱引用账本 _async_client_loops[loop_id] = weakref.ref(loop) +
   weakref.finalize(loop, cls._drop_loop_client, loop_id, wref)；_drop_loop_client() 用**非阻塞**加锁（GC 可能发生在持锁线程内，阻塞加锁会自死锁），
   并用 **wref 对象身份校验**防 ABA（id(loop) 会被回收复用给新循环时，迟到的 finalizer 不得误删新条目）。
3. **兜底剪枝** _prune_dead_loops()：创建新客户端前，摘掉「弱引用已失效（循环被 GC）」**或「loop.is_closed()」**的残留条目（调用方已持 _instance_lock，该锁不可重入）。
   **只摘条目、不做异步 aclose**：客户端 limits 已设 max_keepalive_connections=0（请求结束即关连接，无 keep-alive 连接可关），
   而在已关闭的循环上挂关闭任务会引入 Task was destroyed but it is pending 这类新风险。

**一键退路**：环境变量 AITOY_MACLIENT_PATCH=0 → 行为与补丁前完全一致，无需改文件。

## 3. 补丁**不做**什么（边界）

- 不覆盖**触发链①**（openai SDK 每次 openai.OpenAI(...) 自建上下文，占 46 次中的 12 次；config/manage_api_client.py 占 32 次）。属后续可选扩展，不在本包范围。
- 不改镜像、不改 core/connection.py、不动守护线程本身（只在被调用侧收敛资源）。
- 不宣称「内存已修复」；不替代 trim 缓解；不改变任何业务返回语义（7 项功能等价性检查全绿）。

## 4. 交付物（清单与 sha256）

| 文件 | sha256(前16) | 说明 |
| --- | --- | --- |
| manage_api_client.py.orig | 12eeafc615da8cff | 从云端容器导出的补丁前基线（= 镜像内生效版本，11199 B） |
| manage_api_client.py.patched | 59c52533dbe89433 | 补丁后文件（部署时上传为 /opt/xiaozhi/patches/manage_api_client.py） |
| manage_api_client.patch | 0600cab9abdf4ae3 | git diff --no-index 统一差异（人工复核用，114 增 / 7 删） |
| mock_verify_maclient.py | 21ecddc03c15a79e | 离线 A/B 验证脚本（零成本、不连公网） |
| 9aa-apply-maclient-patch.sh | 40b17b63879923bb | 云端部署脚本（--check / --dry-run / apply / --force） |
| 9ab-rollback-maclient.sh | 78141edf99f7b83b | 云端回滚脚本（--status / 默认回滚 / --env-off） |
| mock-verify-run4.txt | cd937800c60b17e4 | 最近一次离线验证的完整输出（退出码 0） |

配套脚本落在部署脚本目录（本机 cloud-deploy/scripts/，上传到 /opt/xiaozhi/scripts/）：9aa-apply-maclient-patch.sh、9ab-rollback-maclient.sh。
注：早先占位名 98/99 在云端已被 98-variant.sh / 99-clean-report.sh 占用，故改用 9aa/9ab。

## 5. 部署（验收**全部结束**后才执行）

```powershell
# 0) 本机上传（补丁 + 基线 + 两个脚本 + 验证脚本留档）
scp -i C:\Users\26922\.ssh\aitoy-expo-key.pem C:\AITOY\_tmp\cloud-expo-20261015\patch-candidate-4\manage_api_client.py.patched ecs-user@8.138.210.26:/tmp/mac.patched
scp -i C:\Users\26922\.ssh\aitoy-expo-key.pem C:\AITOY\_tmp\cloud-expo-20261015\patch-candidate-4\manage_api_client.py.orig    ecs-user@8.138.210.26:/tmp/mac.orig
scp -i C:\Users\26922\.ssh\aitoy-expo-key.pem C:\AITOY\_tmp\cloud-expo-20261015\cloud-deploy\scripts\9aa-apply-maclient-patch.sh ecs-user@8.138.210.26:/tmp/
scp -i C:\Users\26922\.ssh\aitoy-expo-key.pem C:\AITOY\_tmp\cloud-expo-20261015\cloud-deploy\scripts\9ab-rollback-maclient.sh ecs-user@8.138.210.26:/tmp/
# 1) 落位（/opt/xiaozhi/patches 是 compose 的相对挂载源，需 sudo）
ssh -i C:\Users\26922\.ssh\aitoy-expo-key.pem ecs-user@8.138.210.26 'sudo install -m 644 /tmp/mac.patched /opt/xiaozhi/patches/manage_api_client.py && sudo install -m 644 /tmp/mac.orig /opt/xiaozhi/patches/manage_api_client.py.orig && sudo install -m 755 /tmp/9aa-apply-maclient-patch.sh /opt/xiaozhi/scripts/ && sudo install -m 755 /tmp/9ab-rollback-maclient.sh /opt/xiaozhi/scripts/'
# 2) 三态：只读体检 → 演练 → 真部署
ssh -i C:\Users\26922\.ssh\aitoy-expo-key.pem ecs-user@8.138.210.26 'sudo bash /opt/xiaozhi/scripts/9aa-apply-maclient-patch.sh --check'
ssh -i C:\Users\26922\.ssh\aitoy-expo-key.pem ecs-user@8.138.210.26 'sudo bash /opt/xiaozhi/scripts/9aa-apply-maclient-patch.sh --dry-run'
ssh -i C:\Users\26922\.ssh\aitoy-expo-key.pem ecs-user@8.138.210.26 'sudo bash /opt/xiaozhi/scripts/9aa-apply-maclient-patch.sh'
```

脚本自动完成：备份 compose → 在 ./patches/connection.py: 那一行**前**插入
      - ./patches/manage_api_client.py:/opt/xiaozhi-esp32-server/config/manage_api_client.py:ro
→ (cd /opt/xiaozhi && docker compose -f docker-compose.cloud.yml config --quiet) 校验（失败自动还原）→ up -d --no-deps xiaozhi-esp32-server（只重建语音容器）
→ 复核：容器内 sha256 = 补丁 sha256、python3 ast.parse 通过、healthz=200。
两道闸：① 当前 TTS 上限=400000（acceptance 预设）时拒绝部署（判定验收进行中）；② 镜像内文件 sha256 与基线不一致时拒绝部署（需 --force）。

## 6. 回滚

```bash
sudo bash /opt/xiaozhi/scripts/9ab-rollback-maclient.sh --status    # 只读：现在挂没挂补丁、容器内 sha256、开关、healthz
sudo bash /opt/xiaozhi/scripts/9ab-rollback-maclient.sh            # 删挂载行 + 重建 + 复核容器内 sha256 回到基线
sudo bash /opt/xiaozhi/scripts/9ab-rollback-maclient.sh --env-off   # 保留挂载文件，只把 AITOY_MACLIENT_PATCH=0 写进 .env 后重建
```

## 7. 离线验证（零成本，已跑通，退出码 0）

```powershell
cd C:\AITOY\_tmp\cloud-expo-20261015\patch-candidate-4
python -X utf8 mock_verify_maclient.py --cycles 12   # 退出码 0 = 全部断言通过
```

脚本用 FakeAsyncClient 精确复刻「verify=True → 每个新客户端各建一个 ssl.create_default_context(cafile=certifi)」，
四组对照（A=补丁前，B/C=补丁后；A1/B=循环对象被 GC，A2/C=循环已关闭但仍被强引用）：

| 组 | create_default_context | 存活 SSLContext | 类级字典条目 | 客户端上下文去重 | 折算原生字节 |
| --- | --- | --- | --- | --- | --- |
| A1 orig（循环被回收） | = 存活客户端数 | = 客户端数（各一个） | 强引用住每个客户端 | 无共享 | — |
| A2 orig（循环已关闭但仍被引用） | 13 | 13 | 13 | 13（无共享） | ≈12.2 MiB |
| B patched（循环被回收） | **1** | **1** | **1** | **1（全复用）** | ≈0.9 MiB |
| C patched（循环已关闭但仍被引用） | **1** | **1** | **2**（只留活循环） | **1（全复用）** | ≈0.9 MiB |

A 组同时还印证了 id(loop) 复用的副作用：A1 组 12 次 cycle 只产生 2–3 条条目（旧 id 被复用后会命中缓存返回上一个客户端），
A2 组把循环对象强引用住则确定性得到 cycles+1=13 条条目、13 个各自独立的上下文。
另有 **ABA 身份校验** + **7 项功能等价性检查**（正常返回 / code=10041 → DeviceNotFoundException / code=10042 → DeviceBindException /
其他业务码 → 抛 Exception / ConnectError 重试 2 次后成功 / safe_close 清空类级字典 / 关闭后再调用抛明确异常）全部 PASS。

## 8. 部署后的云端效果验证（验收完成后）

1. bash /opt/xiaozhi/scripts/94-rss-curve.sh start /opt/xiaozhi/logs/rss-curve-maclient.csv（逐 15s 曲线；列 ts,phase,rss_kb,threads,anon_kb,syn_sent,trim_count）。
2. 看 sitecustomize v5（sha256 0b30e7aa…）的 ssl-state 行：created 增速不变（业务照旧建客户端），但 alive_ctx 应长期 ≤1、clients（_async_clients 条目）应随断开回落而不是纹丝不动。
3. 同 10 路夹具跑与验收同长度的对照轮，比较 RSS 斜率与 inuse（L2 探针口径）；期望「≈964 KiB × 存活上下文数」这一项被消掉（验收 6 cycle ≈40 上下文 ≈37 MB 量级）。
4. 复跑 scripts/37-cost-audit.py 与余额口径，确认无成本副作用（本补丁不碰计费路径）。

## 9. 已知限制与风险

- **id(loop) 复用**：生产实测 46 次 create_default_context 只留下 32 条字典条目 ⇒ 约 30% 的 loop id 被回收复用，此时旧代码会**返回上一个（已随旧循环失效的）客户端**。
  补丁的 _prune_dead_loops() 会在创建前清掉这类死条目，顺带修掉这个潜在功能性隐患；但「客户端绑定已关闭循环」在生产未做端到端复现，属**附带改善**，不写进承诺。
- 补丁只影响 config/manage_api_client.py 这一条链路；openai SDK 那条（12/46 次）仍需后续单独立项。
- 若日后替换镜像内的该文件（升级基础镜像），挂载会覆盖新版本 → 部署脚本的 sha256 闸会拦住（基线不一致即拒绝，需人工核对）。
- 部署/回滚都会重建语音容器（会掐断在途连接）：必须避开验收与任何压测窗口；脚本已内置 acceptance 上限闸。
