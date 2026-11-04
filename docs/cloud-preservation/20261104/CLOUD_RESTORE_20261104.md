# AITOY 云服务器保全与换云恢复入口 · 2026-11-04

本次目标是保存阿里云 ECS `launch-advisor-20261010` 到期前的服务状态，供以后换云恢复。通知中的到期时间为 **2026-11-11 00:00（北京时间）**。备份只代表清单记录的采集时点，之后的新写入需要再补备份。

归档仓库：`izzyHuCN/aitoy-archive`（私有）。Release：`cloud-preservation-20261104`。最终验收状态必须查看同目录 `CLOUD_VERIFICATION_20261104.json`；进行中的分卷不能当作完整恢复点。

## 先理解上次归档和这次备份的区别

2026-10-24 归档主要保留本机源码、会话、资料和当时的导出件。它不能自动包含后来云端的新数据或容器修改。本次另保存主服务与隔离环境的实时数据库、文件、镜像和操作系统配置。旧归档仍保留，不覆盖。

## 备份范围

| 内容 | 归档方式 |
|---|---|
| 两套 MySQL、各30张业务表，含账号与系统表 | 单事务逻辑导出，含存储过程、事件、触发器；每套另记录68张实际表的记录数 |
| 两个 Redis | 成功的BGSAVE快照；保留原始过期时间，未来恢复时已过期缓存自动消失属预期 |
| `/opt/xiaozhi`、`/opt/xiaozhi-iso`、上传文件、补丁、模型资源、隐藏配置 | 应用文件包与系统文件包；运行中的MySQL目录不作为首选恢复源 |
| 9个容器当前可写层 | 不暂停服务创建快照镜像；挂载数据另行备份 |
| 原有6个命名镜像，包括当时的工具镜像 | 与快照镜像一并Docker保存，避免未来同名latest标签变化 |
| `/etc`、`/home`、`/root`、其余系统文件、软件包清单、定时任务、主机防火墙、Nginx、SSH与证书资料 | 系统文件包、应用包与加密元数据 |
| EFI分区、磁盘分区表、云实例基础元数据 | 单独保留，供排查与参考 |

Docker镜像内容在独立镜像包中完整保存。系统文件包排除重复的Docker镜像blob、解包层和联合挂载视图，覆盖关系记录在索引和元数据中；它们不是漏掉的业务卷。当前挂载数据均在上述`/opt`目录，无额外命名数据卷。`/proc`、`/sys`、`/dev`、`/run`与本次临时备份工作区不作为持久资料复制。运行中的socket不具备可迁移意义。

本备份是可移植的文件、数据库与容器恢复包，**不是整个运行中磁盘的原子块级镜像**。不能把旧`/etc`、Docker内部目录和引导信息直接覆盖到新云系统。

## 解密密钥

继续使用原电脑上的 `%USERPROFILE%\.aitoy-archive-key\identity.txt`。它是归档解密密钥，不是SSH登录私钥，未放入备份或GitHub。丢失它将无法解开密文。更换电脑前自行安全迁移。

旧服务器登录资料已在此前的`closeout-20261024` Release独立加密包中；本次加密元数据也保存必要的连接与清单资料。它们均不能代替新云实例自己的初次登录方式。

## 1. 下载与校验

需要GitHub私有仓库权限、GitHub CLI、Python 3，以及官方age工具。使用本次归档库`tools/restore_cloud_archives.py`，不需要恢复旧本机完整工程。

```powershell
gh repo clone izzyHuCN/aitoy-archive
cd aitoy-archive
New-Item -ItemType Directory -Path cloud-download
gh release download cloud-preservation-20261104 --repo izzyHuCN/aitoy-archive --pattern backup-index.json --dir cloud-download
python tools/restore_cloud_archives.py --index cloud-download/backup-index.json --identity <identity.txt路径> --destination cloud-decrypted --age <age.exe路径> --download
```

工具按索引逐份下载分卷、核对大小和SHA-256、拼接、解密，再核对压缩包SHA-256。它不启动服务。Linux同理，替换路径和age命令名即可。

不要手动只下载第一卷；一个压缩包对应的全部分卷都齐全才能完整解密。不同压缩包分别加密，不能把所有包的分卷混成一条流。

## 2. 新云准备

优先使用 **x86_64 / amd64、Ubuntu 22.04**，至少按原机4 vCPU、8GB RAM及充足磁盘空间规划。这里是恢复旧服务的资源基线，不是新LLM训练机的规格。ARM实例不能直接运行这些amd64镜像。

安装Docker Engine、Docker Compose插件、Python 3、GNU tar、zstd、age。恢复脚本不使用原机Docker数据目录，不依赖远端镜像latest标签。大包传输和解密需要临时空间，先核对索引中的容量。

把已校验的解密压缩包、`decryption-report.json`、恢复脚本放到新机。敏感目录仅由管理员读取。不要把解密文件放到网站公开目录。

## 3. 准备隔离恢复目录

在新云执行，路径必须是新的空目录：

```bash
sudo python3 prepare_cloud_restore.py --archives /srv/cloud-decrypted --destination /srv/aitoy-restored
```

这一步会：

1. 验证归档相对路径，将应用包解到新目录的`state/`下，保留权限与属主。
2. 加载归档中的镜像，不重新拉取可能已变化的上游镜像。
3. 从实际容器检查记录生成`compose.restore.json`，保留容器命令、环境配置、挂载目标和网络别名。
4. 创建新的MySQL数据目录，以逻辑备份恢复；Redis从RDB恢复，初始关闭AOF以确保读取该RDB。
5. 使用内部Docker网络、仅回环地址的主机端口，默认端口加20000，避免与其他服务冲突。

它不会把旧`/etc`写入新系统，也不会立即启动容器。Compose文件含原有凭据，应保持私有。

## 4. 先导入数据库

```bash
sudo python3 start_cloud_restore.py --destination /srv/aitoy-restored --profile primary
```

启动主环境的MySQL和Redis，等待数据库初始化，核对SQL备份SHA并只导入一次。MySQL事件调度器保持关闭，避免历史事件在验证阶段执行。完成标记保存后，重复调用不会再次导入同一份备份。

隔离环境的数据也保留。确需恢复时使用`--profile isolation`，不要把两套数据库或Redis混接。

## 5. 离线启动与检查

先启动管理端：

```bash
sudo python3 start_cloud_restore.py --destination /srv/aitoy-restored --profile primary --start-web-only
```

检查容器状态、数据库表数、角色、设备绑定、上传资源与管理端。端口映射计划为28002且只监听127.0.0.1，但Docker内部网络可能故意不发布主机端口（本次Docker 29验证如此）。隔离阶段用同一内网中的探针检查HTTP响应：

```bash
sudo python3 check_cloud_restore.py --destination /srv/aitoy-restored --profile primary
```

未带设备身份的OTA请求可能返回4xx，这只验证HTTP路由可响应，不代表实机验收通过。需要同时启动语音后端时：

```bash
sudo python3 start_cloud_restore.py --destination /srv/aitoy-restored --profile primary --start-apps
```

完整应用启动工具会检查可用内存；旧云上保留原服务时不应强行再运行一整套。离线网络用于避免在测试时联系真实供应商或收到真实设备流量。停止的视频站保留为`retired`配置，不会默认启动；先前已删除的视频不在当前文件备份中。

## 6. 正式换云仍需完成的配置

换云后IP、域名解析、云防火墙和证书环境会变化。ECS磁盘备份无法替你续租旧公网IP、迁移云账号资源或保证多年后的第三方API密钥仍有效。

上线前至少处理：

- 新服务器SSH登录、云侧安全组、操作系统防火墙、Nginx与TLS；旧配置留档供对照。
- 管理台中的`server.websocket`、`server.ota`及配置中仍引用旧地址的项目；必要时修改设备地址或DNS。
- 外部ASR/TTS/LLM、音乐、天气等账号的有效性与权限，按当前产品路线重新决定是否启用。
- 在确认供应商配置及预算后，将验证用内部网络调整为正式网络；网络属性变化可能需先对恢复项目执行compose down（不带-v），重建网络后再启动，数据保留在runtime目录。主机端口仍可保持回环，通过SSH隧道访问管理端，正式设备接入由Nginx提供TLS入口。不要把MySQL和Redis端口公开。
- 独立实机测试与预算控制。本轮归档不自动调用收费语音或LLM服务验证。

如果需要沿用原始主机端口，可在新的空恢复目录准备时指定`--port-offset 0`；默认仍仅监听回环。不要在原服务所在主机上用相同端口重复起服务。

## 7. 系统留档如何使用

`root-filesystem.tar.zst`用于查找旧系统文件、日志、服务与配置；`efi-partition.img.zst`及分区表用于参考。迁移应用时，优先使用逻辑数据库与应用包。不要在新机直接替换整套`/etc`、`/var/lib/docker`或分区表，也不要直接用运行中采集的MySQL物理目录启动数据库。

详细采集范围、文件校验、数据库恢复结果、镜像引用和验证限制见验收报告。若包或密钥缺失，先停止恢复，不能将一次部分解压写成“全部恢复完成”。
