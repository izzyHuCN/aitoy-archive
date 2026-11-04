# AITOY 历史与原始资料归档

- sessions/：Codex 与 Harness 脱敏阅读副本和索引。
- history/workspace/：历史实验、排障、交付和计划文档。
- experiments/：桌面机器狗各版本、已暂停的 AITOY_NEW 源码快照。
- catalog/：来源映射、文件清单和归档分类。
- tools/：分卷校验、解密及恢复工具。
- GitHub Release closeout-20261024：完整原始记录、Git 元数据、资料、固件和敏感配置的 age 加密包。

本仓库保持私有。原始数据均保留来源路径和 SHA-256；普通仓库内容经过脱敏，不能将其中 REDACTED 占位值用于生产。原始会话格式得到保留，但不保证能重新导入任何特定版本的原生应用；独立阅读和搜索不依赖原应用。

解密私钥不在本仓库。恢复流程见 AITOY/RESTORE.md。对第三方素材和组件，本归档不授予公开发布或商业再分发权限。

原始会话经来源复核，当前共有 133 份快照、123 个不同会话。自动注入的技能目录不作为跨目录关联依据。
完整脱敏事件为 .jsonl.zst，大 Markdown 全文为 .md.zst，使用 tools/read_session.py 读取。原有新路线仓库 [AITOY_NEW](https://github.com/izzyHuCN/AITOY_NEW) 保持原状，归档中另有实验快照。

## 2026-11-04 云服务器到期保全

私有 Release `cloud-preservation-20261104` 保存两套数据库、文件、容器镜像及系统留档。[换云恢复说明](https://github.com/izzyHuCN/aitoy-archive/blob/main/docs/cloud-preservation/20261104/CLOUD_RESTORE_20261104.md)；最终校验和恢复边界见同目录 CLOUD_VERIFICATION_20261104.json。归档解密密钥不在GitHub。
