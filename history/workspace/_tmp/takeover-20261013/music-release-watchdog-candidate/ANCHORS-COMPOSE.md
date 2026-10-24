# compose 锚点（音乐支线引用）

机器狗「小星」接入后，compose 锚点由 776bb676… 变为 **6dfc590fd85da2651152cf56c98b60018d06f231d42bc297a2051a36ef0b85a7**，变更**仅**新增第 86 行只读挂载：

```
- ./patches/dog_r1_edge.py:/opt/xiaozhi-esp32-server/core/providers/tts/dog_r1_edge.py:ro
```

经用户授权的口径：部署硬闸若校验旧 compose SHA，先把失败对照到这一条已授权变更，再把已核锚点更新为 6dfc59…；**其它检查一律不放宽**。详见 `../../ANCHORS-DEPLOY-20261014.md`。

本候选目录内**没有**硬编码旧 compose SHA（已 grep 核对，0 命中）。
