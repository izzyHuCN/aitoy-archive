# 云安全中心「非常用地登录」两条告警的只读核查证据（2026-10-13 15:07–15:10 +08）

## 结论
两条告警均定性为**误报/内部登录**：告警时刻分别对应我方执行机的两条密钥登录记录。

| 告警时刻 (+08) | 对应 sshd 记录 | 来源 IP | 用户 | 方式 | 归属 |
|---|---|---|---|---|---|
| 2026-10-12 12:36:50 | Oct 12 12:36:41 / 12:36:43 `Accepted publickey` | `183.36.237.145` | `ecs-user` | publickey | 我方执行机（ChinaNet AS4134 广州；12:28:57 首次出现）|
| 2026-10-13 11:19:15 | Oct 13 11:19:13 `Accepted publickey` | `183.34.115.76` | `ecs-user` | publickey | 我方执行机当前出口（ChinaNet AS4134 广州；11:12:06 首次出现）|

## 关键事实
- 全量 `Accepted` **1,206 次，100% `publickey`**，密钥指纹唯一 `SHA256:REDACTED` = 本地 `C:\Users\26922\.ssh\aitoy-expo-key.pem`（`ssh-keygen -lf` 实测一致），亦为 `ecs-user` 与 `root` 两处 `authorized_keys` 的唯一条目 ⇒ 无第三方成功登录。
- 成功登录来源 IP 仅三个，均为我方动态出口：`14.219.55.57`（深圳，Oct 10 17:53:50 → Oct 13 01:24:50，831 次）、`183.36.237.145`（广州，Oct 12 12:28:57 → 14:15:32，110 次）、`183.34.115.76`（广州，Oct 13 11:12:06 → 现在，265 次）。两次告警都在出口 IP 切换后的首个登录之后约 7–8 分钟出现。
- 无任何 `100.100.*` / 内网 / Workbench 来源的成功登录；无非 `ecs-user` 成功登录。
- 失败尝试 3 天合计 23 次（`47.92.69.33`×6、`59.82.83.121`、`8.134.157.132`、`113.215.188.12`、`36.137.169.74`(ubuntu×2)、`74.82.47.3`、`64.62.197.145`、`85.217.149.0`、`18.97.26.51`），全部失败；另有 Oct 11 11:53 `ecs@14.219.55.57` 一次 = 我方用户名手误。
- 基线干净：用户仅 `root` + `ecs-user(1000)`；`/etc/passwd|shadow|group` mtime = 2026-10-10 18:05；`/etc/sudoers.d` 仅 `90-cloud-init-users`；root crontab 空、`/etc/cron.d` 仅发行版条目；`authorized_keys` 两处均 1 行、mtime 2026-10-10 17:44（root 那条带阿里云强制命令，阻断 root 直接登录）；近 3 天 `/etc`、`/usr/local`、`/root` 新增文件仅我方产物；无新增 setuid；无 `su` 提权痕迹；监听端口 22/80/8000/8002/8003(loopback)。
- 配置：`PasswordAuthentication no`、`PermitRootLogin yes`（`/etc/ssh/sshd_config:125-126`）、`maxauthtries 6`；`ufw inactive`、iptables `INPUT ACCEPT`（无主机防火墙，22 端口对外全靠安全组）。

## 建议（改动需用户批准）
1. 云安全中心把三个出口 IP 记入常用登录地/白名单，**保留告警本身**（不整类关闭）。
2. 可选加固：`PermitRootLogin prohibit-password`；安装 fail2ban 治爆破；**不建议**做 SSH 源 IP 白名单（动态 IP 会自断）。
3. 无需轮换密钥（无泄露证据、无新增 key/用户/后门）。

## 文件
6fa36b26a52d3146dbb9f11c7dd6ba9d006660438ffd10af46c40718933b1470  sec-audit-20261013-1.log
4aa0d314639007722828864c7e620b44040756f306977f2e2a1b40b98506c6dc  sec-audit-20261013-2.log
dbb4f290ea835cc422a4c0a6d9c2ac826a0fa110b716c4f7307039ac0d2de0e0  sec-audit-20261013-3.log
dbcb184708216997fa8f715e59b57df33970885c772679507c4789335fca6ebf  sec-audit-20261013-4.log

采集方式：`batch-B3-20261013\_sec{1,2,3,4}.sh` 经 scp 上传后以 `ecs-user` 只读执行（`last/lastb/who/ss`、`auth.log` 全量 grep、`sshd -T`、`authorized_keys` 清点、用户/组/定时器/防火墙/进程基线、持久化痕迹扫描）。