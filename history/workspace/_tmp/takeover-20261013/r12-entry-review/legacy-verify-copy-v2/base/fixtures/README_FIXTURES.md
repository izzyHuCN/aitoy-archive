# fixtures/ — 合成占位夹具（**不是音乐资源包**）

本目录里的每一个文件都是**脚本生成的占位物**，用途只有一个：让 `selftest_music.py` 在**零网络**条件下验证
「过滤 → 下载 → 截断 → 交付」这条链路。

## 文件与生成方式

| 文件 | 大小 | 内容 |
|---|---|---|
| `make_fixtures.py` | — | 生成下列 wav / json 的脚本（纯合成，无外部素材） |
| `tone_a_24k_mono.wav` | 48,044B | 24000Hz / 单声道 / 1.0s 正弦音（充当「下载到的原始音频」） |
| `tone_b_24k_mono.wav` | 24,044B | 24000Hz / 单声道 / 0.5s 正弦音（充当「ffmpeg 转码产物」） |
| `silence_24k_mono.wav` | 12,044B | 24000Hz / 单声道 / 0.25s 静音（边界用例） |
| `tone_48k_stereo.wav` | 48,044B | 48000Hz / 立体声（验证重采样/降混参数被正确传递） |
| `jamendo_tracks_sample.json` | 2,252B | 合成曲目报文：2 条 `https` 正常条目 + 1 条 `http`（**必须被过滤**）+ 1 条缺 `audio`（**必须被过滤**）；域名故意用 `example.invalid` |
| `jamendo_nokey_error.json` | 219B | **真实的无 client_id 错误报文 verbatim**（2026-10-13 由广州 ECS 免费 GET 取得）：`{"headers":{"status":"failed","code":5,"error_message":"Jamendo Api Invalid Client Id Error: Your credential is not authorized..", ...},"results":[]}` |

## 硬性声明

1. **不是音乐**：全部音频是正弦音/静音，没有任何第三方作品，**不构成音乐资源包**，不得当作候选曲库上线。
2. **不得入镜像/不得分发**：这些夹具只服务离线自测；生产容器里不需要它们。
3. **不得长期保留真实曲目**：测试真实 API 时也必须只取元数据 + 单曲临时下载，且立刻删除（见 `README_MUSIC.md` §3）。
4. **不含任何凭据**：`jamendo_tracks_sample.json` 里的 `client_id` 字段只是字符串占位（`fixture-only`），不是可用 key。
