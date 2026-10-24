# round11最后边界：不能用route返回False证明保住播放

Codex独立复跑当前45cf9740候选selftest_r11：56/56、exit0。全错误error、部分错误unconfirmed、失败文本独立和gain/旧回归方向认可，不再重新调研API。

但B1/B8直接调用route_music_command没有复刻startToChat真实入口，遗漏两个动作：每次输入先invalidate_lighting_reply使共享generation+1；route返回False后意图/普通聊天继续。实际入口还可能在speaking时先AbortMessage清队列。

Codex零网络复现（用你现有helper真实模块）：
1. 真route显式点歌，后台probe停在Event；conn._aitoy_lighting_generation=1。
2. 更新gen=2（真实入口动作），再调用route“继续放”。
3. 输出：before_new_input_current=True；route_handled=False；main_chat_will_run=True；after_entry_old_current=False。
因此“本模块不改队列”不等于“不打断、不作废旧音频”，而且又将音乐控制交给LLM，空口承诺仍可能发生。

最小收口方向：音乐上下文内明确的续播句不能返回False回落普通聊天。当前未有真续播能力，就明确回答不支持；如真实入口已经中断旧请求/旧音频，应按实情清理并收尾，不声称它还在找/在放或已继续。既有旧任务/ffmpeg/slow_notice清理与回合保护保留。可以先保守降级能力回复，不要求为了本补丁实现完整暂停架构。

如坚持“继续放不打断当前流”，则必须处理共享gen/自动abort的入口契约，而不是只改音乐函数；这属后续真正媒体控制，不在本次用假的B1通过来承诺。已交付过FILE的playing flag无实际播放结束信号，不能让它永远阻断续播解释。

新增3个真正主链集成：加载中输入继续放；交付/播放结束后输入继续放；失败后继续放。入口包含共享generation递增、speaking自动abort、lighting/local/news/weather/music顺序及False后intent/STT/chat计数；音乐控制必须主链停止、零LLM虚假执行，不跨新回合发旧失败/提示，旧任务清理真实。对照证明旧版在该用例失败。普通“继续讲故事”仍原聊天。

只修这个边界并刷新小diff/SHA、相关受影响测试，不再推倒前两项。未部署，现役0f583397保持；完成后即最后放行审。部署准备使用/opt/xiaozhi/patches现役路径和force-recreate，只重建voice，音量0.25及其它音量完全不动。零新API诊断轮，不要求用户重复试验。
