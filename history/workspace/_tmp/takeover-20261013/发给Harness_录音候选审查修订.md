# 录音候选审查：需修订后再部署

Codex已审实际模块、插入diff、README、自测，并独立复现边界。SHA256SUMS清单15项全部MATCH；VAD前后插入点与16k mono int16 PCM格式接受。现役继续不动。请按以下内容修订候选并回传，不需要重做已完成的源码侦察。

独立复现脚本：`_tmp/takeover-20261013/review_capture_edges.py`；证据：`capture-review-evidence/review-results.json`。不是依赖你报告推断。

## 1. 修好静默到期与过期新会话

复现：设UNTIL约1.2秒后、只送一帧、之后不再调observe。1.8秒后enabled=false，但stopped=null、worker_alive=true、wav不存在、PCM仍打开。原因：worker只看_closed，只有下一次pre触发over_limits才stop。expiry自测持续送帧并人工finalize，未覆盖真实“静默/断开”场景。

另复现：先enabled()加载配置，等UNTIL过期，再来首次目标音频，_state_for仍创建文件与线程（sessions_used=1）；_config缓存非空，_state_for未检查当前是否到期。

修改：worker在自己的有限超时循环里检查截止时间/窗口墙钟截止，无需新帧、无需finalize_all即可自动停、排空队列、关闭PCM并合成WAV/meta；_state_for必须在任何会话创建/排队前检查现在是否过期；post不得触发新的文件或会话创建。无时区UNTIL拒绝，别默认为UTC。再补静默、连接停止送帧、过期后新session三个测试，验收自动结束前禁止测试手动finalize代替系统收尾。

## 2. 热路径不能写盘；严格全局90秒窗口

_state_for当前在observe线程与_LOCK下调用st.open_files（mkdir/chmod/open/write_meta），且打印flush。首次调用会阻塞音频链；一组本地低延迟自测不证明慢磁盘环境下无阻塞。把文件创建/元数据/打印移进worker。主链只做MAC判断、短锁计数和有界put_nowait；开文件失败需要worker统一标失败/收尾，不能每帧重复open失败并泄漏FD。

MAX_SECONDS当前只计算每session已解码时长，网络稀疏时墙钟可超过90秒；第二session可另录90秒。请区分并同时限制**首次目标采样起的全局墙钟窗口<=90秒**、全局实际解码时长<=90秒、绝对UNTIL；2个session共用窗口与预算。配置只允许收紧，不能用env把90秒/5MiB/2session提升到999/99999999/99（独立复现已确认当前可提升）。输入rate/channels以已确认16k mono固定值为准，或严格校验，不以随意env数值误写WAV头。说明5MiB是采集PCM负载预算还是磁盘总占用，PCM+WAV双份不得声称仅单份大小。

补测试：worker文件创建人为阻塞>=100ms，pre返回不得等待它；两个session跨墙钟截止共享预算；no-packets墙钟到期；超范围env被拒绝/夹紧。与主链调用相互独立，采集失败不关闭主WS。

## 3. 录音与VAD时间线必须可对应

observe_post_vad当前没有_closed检查，会在录音停了后无限追加vad计数，统计与WAV不对应；它还调用_state_for（可能创建文件）。仅累计true/false也无法对齐具体哪段话被判静音或何时尾点。

请给每帧单调序号、墙钟/单调钟、长度与have_voice（以及VAD返回后的client_have_voice/client_voice_stop状态，若属性不存在就注明）在worker落一个有界时间线；主链只观察，不重复调用VAD、不改conn状态。pre/post须同一帧关联；录音未接受、过期或_closed时post也停止，或在数据中明确区分未录音观察。记录足以让离线WAV采样位置对齐VAD状态变化。

区分seen/queued/written/dropped/write_failed的帧和字节。当前bytes/decoded_ms先计数再queue.put，queue满或磁盘失败时meta会大于实际WAV，而仅总drops不能知道缺哪段。记录丢弃序号/时间与实际写入映射；write_errors/drop>0仍只表示取证缺失，不能当主链缺失。worker写JSON需要一致快照，别边遍历主线程正在修改的per_second/gaps字典列表；短锁拷贝后在锁外写盘。

补停后post、pre队列满+post、写失败、统计快照并发与序号映射测试。记录必须只针对63:d4，不采别的MAC。

## 4. 从创建时就限定权限，文档启停准确

PCM已用os.open(600)，但meta.tmp和wav用普通open/wave.open创建后才chmod，生成期间权限受umask控制。在Linux worker中用os.open(...,0600)创建meta临时与WAV，再fdopen交给JSON/wave；不是只验最终文件权限。目录700保持。

README写“改UNTIL为过去时刻即停”的说法需明确：配置只在进程启动读一次，修改compose必须仅重建voice，不能说修改文件便立即软停。别使用20:30示例绝对时刻直接部署（执行时可能已过期）；现场由部署时刻与用户开测安排生成新截止时间。修订包保持默认关闭，先部署关闭状态；后续执行单才启用90秒窗口。

## 交付与边界

保留CURRENT不变，修订模块/diff/README/selftest，重跑已有19项与上述边界，更新SHA清单。不把合成音频当现场证据。无需调用付费API、不写DB、不改模型/caps/302、不重启或覆盖现役。

回传简短结果：各修订点、新增测试、动态上限与静默结束的证据、完整diff。Codex复审后才发部署执行单。此修订是本次审查要求，不是要求用户再次批准同一项取证设计。
