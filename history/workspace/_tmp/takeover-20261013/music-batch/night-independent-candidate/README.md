# 独立试听起点校验候选（未合入/未部署）

修复窗口脚本mark失败仍说成功。仅第5步：检查脚本存在、真实退出码、成功输出标记与本次生成时间戳；失败退8且不打印WINDOW_OK。部署已成功，不自动回滚、不建议再次go，只修复起点标记。

测试为本机临时目录+假deploy/check/listen，6情形；不连接云、Docker、手机，不调用API。详见mark-test-results.json。MARK_STAMP仅为测试注入，生产默认沿用既有listen-marks/before.stamp。

主线载荷/脚本/清单未更改，必须由主线审阅合入、复测并重出哈希后才能成为可部署件。
