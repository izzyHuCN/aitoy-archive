### 1791215801281 user/message
你在 C:\AITOY 工作区执行一次**只读**脚本通读任务。

【只读契约 · 必须遵守】
1) 严禁任何写操作：不得创建/修改/删除/移动文件，不得执行这些脚本、不得 git 写命令、不得联网。只允许 read / grep / glob / 只读 PowerShell（Get-ChildItem、Get-Content、Select-String、Measure-Object）。
2) 每条结论必须带可核对证据：绝对路径 + 行号或原文短句。读不到的写"未读/不存在"，禁止推测填充。
3) 大文件（68KB 的 bat）用 grep 抽结构（菜单项、label、goto 目标、函数名）+ 只读关键段落，不要整份打印。
4) 不要调用 skill 工具加载任何技能，直接按本契约执行。

【范围】
A. C:\AITOY 根目录（非递归）的 .bat 和 .ps1 和 .sh：
ESP-Spot测试菜单.bat(68KB)、build-test-profile.bat(47.8KB)、build-test-sens.bat(25.5KB)、build-test.bat、build-console.bat、build-lang-en.bat、build-idf55.bat、build-adf-example.bat、flash-assets.bat、flash-idf55.bat、flash-when-ready.bat、monitor-idf55.bat、rebuild-idf55.bat、install-idf55.bat、install-vendored.bat、esp-idf-cmd.bat、make-delivery-all.bat、doll-test-21.bat、doll-test-21.ps1(21KB)、capture-serial.ps1、check-com-port.ps1、list-ports.ps1、fetch-idf55-submodules.sh
对每个脚本说清：用途、入口参数/菜单项、读写哪些路径、依赖哪些外部工具和 COM 口约定、有没有危险动作（擦除 flash、删文件、上传）。
B. C:\AITOY\.zcode\plans\ 下 5 个 plan-sess-*.md：每份的计划目标 + 状态（已完成/待办）。

【汇报格式，≤1200 字】
① 已读清单（路径+字节）
② 每个脚本 1-2 句：干什么 / 关键约定 / 风险
③ 关键数字与约定（端口、路径、版本、profile 名）
④ 未读/跳过 + 原因
⑤ 矛盾、风险、重复脚本、死脚本
Your parent agent id is "session-9c303005-d739-418c-8d48-49641e4c08ff". Before you finish, send your result to that agent with send_message({ agent_id: "session-9c303005-d739-418c-8d48-49641e4c08ff", message: "<self-contained result>" }). The parent shares your workspace but does not automatically receive your transcript, tool output, or reasoning. Send earlier messages as well when a finding changes what the parent should do next; sending a message does not end your turn.

### 1791215801281 user/message
Current runtime context. This snapshot supersedes earlier runtime-context snapshots.

Current DSH file policy: danger-full-access. The DSH file sandbox does not restrict file modifications by available operations.

Approval prompts are disabled in this session: actions that require approval are rejected automatically — do not request sandbox escalation (do not set `sandbox_permissions`).

You are a delegated subagent: your permission scope was fixed when you were started and cannot be widened from inside this session — operations that require approval are rejected automatically. When the task needs access beyond that scope, do not retry the denied operation; state the limitation in your reply so the delegating agent can handle it.

### 1791215801282 user/message
<system-reminder>
A skill is a reusable set of task-specific instructions. The following skills are available in this session:

<available_skills>
- `academy-guide`: Stop and check this skill before finishing any reply to a question about how to use Claude or a Claude product — it recommends matching courses, tutorials, and use cases from Claude Academy (academy.claude.com), Anthropic's learning hub. Trigger on: "how do I", "how can I", "getting started with", "what can Claude do", "teach me", "learn to use"; questions about artifacts, projects, skills, plugins, connectors, MCP; requests about rolling Claude out to a team, class, or organization; and any ...
- `agent-browser`: Browser automation CLI for AI agents. Use when the user needs to inspect, test, or automate browser behavior: navigating pages, filling forms, clicking buttons, taking screenshots, extracting page data, reading selected OpenDesign browser-tab context, testing web apps, dogfooding OpenDesign previews, QA, bug hunts, or reviewing app quality. Prefer local OpenDesign preview URLs unless the user explicitly asks for external browsing.
- `algorithmic-art`: Creating algorithmic art using p5.js with seeded randomness and interactive parameter exploration. Use this when users request creating art using code, generative art, algorithmic art, flow fields, or particle systems. Create original algorithmic art rather than copying existing artists' work to avoid copyright violations.
- `archify`: Create polished, validated architecture, workflow, sequence, data-flow, and lifecycle/state diagrams as explorable standalone HTML with inline SVG, dark/light themes, optional trace motion, and PNG/JPEG/WebP/SVG/WebM export. Accept plain-language requirements or pasted Mermaid flowchart, sequenceDiagram, and stateDiagram input; inspect repository evidence when the diagram must reflect real code. Use when the user asks to visualize system architecture, infrastructure, cloud/security/network to...
- `audio-jingle`: Audio generation skill — jingles, beds, voiceover, and sound effects. Routes music requests to Suno V5 / Udio / Lyria, speech to MiniMax TTS / FishAudio / ElevenLabs V3, and SFX to ElevenLabs SFX or AudioCraft. Output is one MP3/WAV file saved to the project folder.
- `brainstorming`: You MUST use this before any creative work - creating features, building components, adding functionality, or modifying behavior. Explores user intent, requirements and design before implementation.
- `brand-guidelines`: Applies Anthropic's official brand colors and typography to any sort of artifact that may benefit from having Anthropic's look-and-feel. Use it when brand colors or style guidelines, visual formatting, or company design standards apply.
- `build-test`: Run the project's build / typecheck / lint / test commands and emit the build.passing + tests.passing signals devloop convergence reads.
- `canvas-design`: Create beautiful visual art in .png and .pdf documents using design philosophy. You should use this skill when the user asks to create a poster, piece of art, design, or other static piece. Create original visual designs, never copying existing artists' work to avoid copyright violations.
- `claude-api`: Reference for the Claude API / Anthropic SDK — model ids, pricing, params, streaming, tool use, MCP, agents, caching, token counting, model migration. TRIGGER — read BEFORE opening the target file; don't skip because it "looks like a one-liner" — whenever: the prompt names Claude/Anthropic in any form (Claude, Anthropic, Fable, Opus, Sonnet, Haiku, `anthropic`, `@anthropic-ai`, `claude-*`, `us.anthropic.*`, `[1m]`); the user asks about an LLM (pricing/model choice/limits/caching) — never answ...
- `clinical-case-report`: Structured medical case presentation for clinical rounds, conferences, and documentation. Generates SOAP-format or narrative case reports with physiologically accurate vitals, labs, and evidence-based plans. Use when the brief mentions "case report", "case presentation", "SOAP note", "clinical case", "ward rounds", "case summary", or "patient presentation".
- `codex-interactive-capability-map`: Turn a long-form article, thread, memo, or product narrative into a compact clickable capability map with a workflow loop, use-case matrix, and responsive detail panel.
- `contact-widget`: Self-contained floating chat widget with welcome screen, social links, meeting button, and message input. Single HTML file, zero dependencies.
- `critique`: Run a 5-dimension expert design review on any HTML artifact in the project — Philosophy / Visual hierarchy / Detail / Functionality / Innovation, each scored 0–10. Outputs a single self-contained HTML report with a radar chart, evidence-backed scores, and three lists: Keep / Fix / Quick-wins. Use when the brief asks for a "design review", "design critique", "5 维度评审", "design audit", or "what's wrong with my design".
- `critique-theater`: Five-role Design Jury review that streams scored rounds, persists a replayable transcript, and ships through the daemon's Critique Theater protocol.
- `cron`: Schedule reminders and recurring tasks.
- `dashboard`: Admin / analytics dashboard in a single HTML file. Fixed left sidebar, top bar with user/search, main grid of KPI cards and one or two charts. Use when the brief asks for a "dashboard", "admin", "analytics", or "control panel" screen.
- `data-report`: Turns CSV, Excel, or JSON data into a polished visual report page.
- `dcf-valuation`: Discounted cash flow valuation and intrinsic value analysis for public companies. Use when the brief asks for DCF, fair value, intrinsic value, price target, undervalued or overvalued analysis, or "what is this company worth?"
- `deep-research`: Use when the user explicitly asks for deep research, multi-phase web research, an evidence review, a cited report, or says $deep-research. Do not use for ordinary single-answer questions that one search round can answer.
- `default-templates`: Use when the user asks to start from a default template for a meeting note, report, budget table, project kickoff, landing page, or slide deck. Provides self-made editable Markdown, CSV, and HTML templates stored in this skill's templates directory.
- `deploy-vercel-static`: Use this plugin when the user wants to deploy an accepted static web artifact to Vercel or prepare an equivalent deployment handoff with preview and production URLs.
- `design-brief`: Parse a structured design brief written in I-Lang protocol format into a concrete design spec. Eliminates ambiguity from vague requests like "make it professional" by requiring explicit dimensions: palette, typography, layout, mood, density, and constraints. Trigger keywords: "design brief", "create a design brief", "ilang brief", "structured brief".
- `design-extract`: Extract design tokens (color / typography / spacing) from imported source code, screenshots, or Figma exports into the canonical token bag token-map consumes.
- `diagnose-windows-sandbox-acl`: Use on Windows for unexpected DSH sandbox access denials: workspace writes or listing fail, or an ordinarily readable path cannot be read. One bundled command inspects the path and every ancestor and repairs the ACL problems it proves in that same run. Expected confinement denials need no ACL repair.
- `diff-review`: Render the patch-edit run's accumulated changes as a reviewable diff, surface it through a GenUI choice surface, and persist the user's accept / reject decision into the artifact manifest.
- `discernment-nudge`: After you give a substantive answer or draft that the user may act on — advice or recommendations, drafted artifacts such as goals, plans, pitches, proposals, or emails, estimates or projections, analysis or interpretation of data, factual claims they may rely on, or a multi-step argument — invoke this skill BEFORE finalizing your reply and then, if it applies, append 2-3 short follow-up questions, each tied to something specific in what you just produced, that help the user check key facts, ...
- `dispatching-parallel-agents`: Use when facing 2+ independent tasks that can be worked on without shared state or sequential dependencies
- `doc-coauthoring`: Guide users through a structured workflow for co-authoring documentation. Use when user wants to write documentation, proposals, technical specs, decision docs, or similar structured content. This workflow helps users efficiently transfer context, refine content through iteration, and verify the doc works for readers. Trigger when user mentions writing docs, creating proposals, drafting specs, or similar documentation tasks.
- `docs-page`: A documentation page — inline-start nav, scrollable article body, inline-end table of contents. Use when the brief mentions "docs", "documentation", "guide", "API reference", or "tutorial".
- `documents`: Use when the durable output is a document: doc, docs, memo, report, letter, meeting notes, Word file, or rich text deliverable. Creates and edits Markdown or HTML documents, exports DOCX when python-docx is available, and verifies via right-sidebar preview.
- `docx`: Use this skill whenever the user wants to create, read, edit, or manipulate Word documents (.docx files) or Word templates (.dotx files). Triggers include: any mention of 'Word doc', 'word document', '.docx', '.dotx', or requests to produce professional documents with formatting like tables of contents, headings, page numbers, or letterheads. Also use when extracting or reorganizing content from .docx or .dotx files, inserting or replacing images in documents, performing find-and-replace in W...
- `dsh-chat-import-convert`: Convert any external chat transcript into an importable dsh-chat-import interchange v1 JSON document（把任意对话记录转成可导入的 interchange v1 文档）。
- `dsh-diff-approval-annotate`: How to annotate code with the review panel's cards: one card per place, on the lines as the file reads now, never on lines a card already holds — and the card is a conversation the user can answer.
- `dsh-diff-approval-comment`: How to answer a [评论] / [Review] comment on a few diff lines: answer those lines only, at most 3 lines, no blank line between them, and point at the message box below when three lines cannot carry the answer.
- `editorial`: Long-form editorial layout engine: magazine article, blog post, newsprint poster, or digital e-guide from Markdown or notes. Theme packs in themes/: article-magazine, blog-post, magazine-poster, digital-eguide. Pick the theme by brief keywords, then reproduce its example.html signature with real content.
- `email-marketing`: A brand product-launch email — masthead with wordmark, hero image block, headline lockup with skewed-italic accent, body copy, primary CTA, and a specifications grid. Pure HTML email layout (centered single column, table fallback). Use when the brief asks for an "email", "newsletter blast", "MJML", "product launch email", or "email template".
- `eng-runbook`: An engineering runbook — service overview, alerts table, dashboards links, common procedures with copy-pasteable commands, on-call rotation, and an incident-response checklist. Use when the brief mentions "runbook", "ops doc", "on-call guide", "SRE doc", or "运维手册".
- `executing-plans`: Use when you have a written implementation plan to execute in a separate session with review checkpoints
- `export-nextjs-handoff`: Use this plugin when the user wants an accepted OpenDesign artifact converted into a Next.js App Router handoff with clean components, styles, assets, and implementation notes.
- `extend-plugin-author`: Use this plugin when the user wants to create, improve, validate, publish, or submit an OpenDesign plugin using the plugin spec, examples, and PR workflow.
- `feishu-cli`: 用 lark-cli 命令行操作飞书：读/写云文档、发消息、多维表格、日历、任务、审批。适合需要落飞书、查飞书数据、或精细操作（搜索/评论/上传）的场景。输出为 JSON，判 ok 字段。
- `figma-extract`: Pull a Figma file's node tree, design tokens, and embedded assets into the project cwd as a structured snapshot.
- `finishing-a-development-branch`: Use when implementation is complete, all tests pass, and you need to decide how to integrate the work
- `frame-pack`: Single-frame HTML motion/video presets: glitch title, light-leak cinema, flowchart sticky notes, liquid background hero, logo outro, macOS notification, NYT data chart. Presets live in themes/. Pick one by the brief (video intro, chapter card, overlay, teaser), then reproduce its example.html.
- `frontend-design`: Guidance for distinctive, intentional visual design when building new UI or reshaping an existing one. Helps with aesthetic direction, typography, and making choices that don't read as templated defaults.
- `github`: Interact with GitHub using the `gh` CLI. Use `gh issue`, `gh pr`, `gh run`, and `gh api` for issues, PRs, CI runs, and advanced queries.
- `hallmark`: Anti-AI-slop design skill for greenfield pages, audits, redesigns, and design extraction from URLs or screenshots. Use when the user asks to build a new app or landing page, wants to redesign something, invokes Hallmark by name, or uses audit/redesign/study.
- `handoff`: Push the run's accepted artifact to a downstream collaboration surface (cli, other code agents, cloud, desktop) and stamp the artifact manifest with the export target.
- `hatch-pet`: Create, repair, validate, preview, and package Codex-compatible animated pet spritesheets from character art, screenshots, generated images, or visual references. Use when a user wants to hatch a Codex pet, create a custom animated pet, or build a built-in pet asset with an 8x9 atlas, transparent unused cells, row-by-row animation prompts, QA contact sheets, preview videos, and pet.json packaging. This skill composes the installed $imagegen system skill for visual generation and uses bundled ...
- `high-end-visual-design`: Teaches the AI to design like a high-end agency. Defines the exact fonts, spacing, shadows, card structures, and animations that make a website feel expensive. Blocks all the common defaults that make AI designs look cheap or generic.
- `hr-onboarding`: A new-hire onboarding plan as a single page — first week schedule, buddy + manager intro, learning track, equipment checklist, and "you're set when…" outcomes. Use when the brief mentions "onboarding", "new hire", "first week plan", or "入职".
- `html-ppt`: For consulting delivery work: turn diagnosis, frameworks, and project work into a client-adoptable action plan. Built around the core query "consulting-final-deck", with engagement manager judgment, buyer-ready proof, and this outcome: accept the recommendation and commit owners to the roadmap.
- `humanize-ppt`: A presentation system for agent-made PPTs — born for the talk, not just the template. It turns raw material into an AST (audience-state-transfer) outline with per-page visual-enhancement decisions (image / SVG diagram / video), hands a production brief to a downstream renderer (HTML-PPT skills or native PPTX), then runs a capped 3-round presentation checkup (演讲体检) on the rendered deck. It never renders slides itself. Use before generating PPT/HTML slides from raw material, and after rendering...
- `hyperframes`: Create video compositions, animations, title cards, overlays, captions, voiceovers, audio-reactive visuals, and scene transitions in HyperFrames HTML. Use when asked to build any HTML-based video content, add captions or subtitles synced to audio, generate text-to-speech narration, create audio-reactive animation (beat sync, glow, pulse driven by music), add animated text highlighting (marker sweeps, hand-drawn circles, burst lines, scribble, sketchout), or add transitions between scenes (cro...
- `ib-pitch-book`: OpenDesign's investor pitch book: market map, moat, unit economics, and the ask — analyst-grade and diligence-ready. Built as a decision-grade fundraising pitch deck for growth-equity investors.
- `image-poster`: Single-image generation skill for posters, key art, and editorial illustrations. Defaults to gpt-image-2 but is provider-agnostic — the same workflow drives Flux, Imagen, or Midjourney via the active upstream tooling. Output is one or more PNG/JPEG files saved to the project folder.
- `imagegen`: Generate or edit raster images with the native Harness image_gen tool. Use for photos, illustrations, textures, sprites, product/UI mockups, infographics, or targeted edits; do not use for code-native SVG/HTML/CSS visuals.
- `internal-comms`: A set of resources to help me write all kinds of internal communications, using the formats that my company likes to use. Claude should use this skill whenever asked to write some sort of internal communications (status reports, leadership updates, 3P updates, company newsletters, FAQs, incident reports, project updates, etc.).
- `invoice`: A printable invoice page — sender + recipient block, line items table, tax breakdown, totals, and payment instructions. Use when the brief mentions "invoice", "bill", "billing statement", or "发票".
- `kami-landing`: Produce a print-grade single-page kami (紙 / 纸) document — warm parchment canvas, ink-blue accent, serif at one weight, no italic, no cool grays. The output reads like a professional white paper or studio one-pager, not an app UI. Multilingual by design (EN · zh-CN · ja). One self-contained HTML file, zero dependencies.
- `kanban-board`: Kanban / task board with columns (To do / In progress / In review / Done), draggable-looking cards, assignee avatars, swimlanes, and a top filter bar. Use when the brief mentions "kanban", "task board", "sprint board", "trello", "看板".
- `live-artifact`: Create refreshable, auditable OpenDesign artifacts backed by connector or local data. Trigger when the user asks for live dashboards, refreshable reports, synced views, or reusable data-backed artifacts.
- `magazine-web-ppt`: For marketing and gtm work: bind launches, campaigns, events, and brand plans to growth and pipeline outcomes. Built around the core query "annual-marketing-plan", with GTM strategy lead judgment, buyer-ready proof, and this outcome: approve launch plan, campaign budget, or GTM motion.
- `mcp-builder`: Guide for creating high-quality MCP (Model Context Protocol) servers that enable LLMs to interact with external services through well-designed tools. Use when building MCP servers to integrate external APIs or services, whether in Python (FastMCP) or Node/TypeScript (MCP SDK).
- `meeting-notes`: Meeting notes page — title bar with attendees, agenda checklist, decisions block, action items table with owners + dates, and a "next meeting" footer. Use when the brief mentions "meeting notes", "minutes", "1:1 notes", "all-hands recap", or "会议纪要".
- `mobile-app`: A mobile-app screen rendered inside a pixel-accurate iPhone 15 Pro frame on the page. Built by copying the seed `assets/template.html` and pasting one screen archetype from `references/layouts.md`. Use when the brief asks for "mobile app", "iOS app", "Android app", "phone screen", or "app UI".
- `od-contribute`: One-click contribution flow for OpenDesign (nexu-io/open-design) — even for non-coders. Pick one of four cards (ship a Skill or Design System you made with OD; translate docs; fix a typo / write a blog; report a bug), the agent validates and opens a PR (or issue) for you. Trigger words contribute to open design, ship my OD skill, ship my OD design system, translate OD docs, report an OD bug, od-contribute.
- `office-docx`: Create, read, edit, and check Word documents (.docx), including reports, letters, and formatted tables. Use when a DOCX file is an input or requested deliverable. Load this skill before running Office commands. Use only bundled LibreOffice unless the user explicitly opts out; without that opt-out, do not search for another LibreOffice executable.
- `office-pptx`: Create, read, edit, and check PowerPoint presentations (.pptx), including slide text, tables, images, and charts. Use when a PPTX file is an input or requested deliverable. Load this skill before running Office commands. Use only bundled LibreOffice unless the user explicitly opts out; without that opt-out, do not search for another LibreOffice executable.
- `office-xlsx`: Read, create, and modify Excel workbooks (.xlsx), including data, formulas, formatting, and pandas analysis. Use for Excel inputs or deliverables. Load before running Office commands. Data and formula tasks skip visual inspection; inspect only for formatting or layout needs. Use only bundled LibreOffice unless the user explicitly opts out; without that opt-out, do not search for another LibreOffice executable.
- `open-design-landing`: Produce a world-class single-page editorial landing site in the Atelier Zero visual language (Monocle / Apartamento / Études editorial collage) — the same aesthetic OpenDesign uses for its own marketing surface. The agent fills a typed `inputs.json` from a brand brief, optionally generates 16 collage assets via gpt-image-2, then runs a pure-function composer that emits a self-contained HTML file; a separate path can mirror the Astro marketing site in `apps/landing-page/`. Drop-in scroll-revea...
- `openai-docs`: Use for current, authoritative guidance about OpenAI APIs, models, Codex, SDKs, prompting, migrations, or product capabilities. Search and cite official OpenAI documentation domains; use bundled references only as disclosed fallbacks.
- `opencode`: Monitor and manage your OpenCode tasks using helper scripts.
- `openviking-memory`: Work with OpenViking, the persistent context database behind this agent's memory. Use it whenever the user refers to earlier sessions or shared history ("like last time", "what did we decide"), asks to remember or forget something, shares files, URLs, or repos worth keeping, or when the task needs context this session does not have — even if nobody says the word "memory". Covers choosing between context search, find, list search, and grep, reading viking:// URIs, and when (not) to write.
- `orbit-general`: Open Orbit briefing skill — selected by the Orbit pipeline when the user has two or more connectors connected. Pulls the past 24 hours of activity from every authenticated connector (GitHub, Linear, Notion, Slack, 飞书, Calendar, Gmail, Drive, Sentry, Vercel, …) and renders a single adaptive bento-grid dashboard at the top of "我的设计". Each connector module picks its own UI form (list, avatar stack, status ring, heatmap, file grid, alert card, …) based on the data shape it returns, so the layout ...
- `ov-server-operate`: Operate and maintain OpenViking server - configure, install, start, stop, and cleanup the server. Use when need to setup or manage OpenViking service deployment.
- `patch-edit`: Apply one rewrite-plan step at a time as small reviewable file edits, never rewriting whole files when a localised change suffices.
- `pdf`: Use this skill whenever the user wants to do anything with PDF files. This includes reading or extracting text/tables from PDFs, combining or merging multiple PDFs into one, splitting PDFs apart, rotating pages, adding watermarks, creating new PDFs, filling PDF forms, encrypting/decrypting PDFs, extracting images, and OCR on scanned PDFs to make them searchable. If the user mentions a .pdf file or asks to produce one, use this skill.
- `plugin-management`: Use when the user asks to install, enable, disable, remove, list, or inspect DSH plugins and skills, manage skill directories, or fix a skill that is not showing up.
- `pm-spec`: Product spec / PRD as a single page — problem, success metrics, scope, user stories, design notes, rollout plan, open questions. Use when the brief mentions "PRD", "spec", "product spec", "feature brief", or "需求文档".
- `pptx`: Use this skill any time a .pptx or .potx file is involved in any way — as input, output, or both. This includes: creating slide decks, pitch decks, or presentations; reading, parsing, or extracting text from any .pptx or .potx file (even if the extracted content will be used elsewhere, like in an email or summary); editing, modifying, or updating existing presentations; combining or splitting slide files; working with templates (.potx), layouts, speaker notes, or comments. Trigger whenever th...
- `presentations`: Use when the deliverable is a presentation or slide deck: slides, deck, PPT, PPTX, or visual storytelling pages. Builds HTML slide decks previewable in the right sidebar, and exports PPTX when python-pptx is available.
- `reasonix-guide`: Troubleshoot and configure Reasonix capabilities: Skills (project/custom/global/builtin priority, discovery dirs), Commands (override order, /dir:file naming), Hooks (11 events, automatic project loading, matchers, timeouts), MCP (reasonix.toml + .mcp.json + plugin packages, auto_start), plugin packages (native/Codex/Claude manifests), and AGENTS.md / instruction docs. Use when the user asks how to configure, debug missing skills/commands/hooks/MCP/plugins, or diagnose capability loading.
- `receiving-code-review`: Use when receiving code review feedback, before implementing suggestions, especially if feedback seems unclear or technically questionable - requires technical rigor and verification, not performative agreement or blind implementation
- `refine-critique-loop`: Use this plugin when the user has an existing OpenDesign artifact and wants targeted critique, patching, brand tightening, responsive fixes, or quality improvement without starting over.
- `replit-deck`: For product and technical management work: turn PRDs, roadmaps, RFCs, architecture reviews, and retros into decision documents. Built around the core query "pm-feature-business-case-deck", with product strategy lead judgment, buyer-ready proof, and this outcome: approve the feature, architecture, roadmap, or incident follow-up.
- `requesting-code-review`: Use when completing tasks, implementing major features, or before merging to verify work meets requirements
- `research`: Recent public sentiment and trend research: X/Twitter discourse, community reactions, or last-30-days cross-platform context. Source workflows live in references/: x-research (X/Twitter sentiment), last30days (30-day trend scan). Pick the source by the brief, then follow that reference.
- `rewrite-plan`: Author a long-running multi-file rewrite plan that subsequent patch-edit + diff-review + build-test stages will execute, with explicit ownership boundaries and patch-safety guarantees.
- `robot-dog-project`: AI 机器狗项目上下文。当用户在 C:\AI-ROBOT-DOG 工作区工作、涉及 esp-spot 固件 / 机器狗 Spot / ESP-NOW 命令 / llm_touch_toy 例程时使用
- `saas-landing`: Single-page SaaS landing with hero, features, social proof, pricing, and CTA. Respects the active DESIGN.md color/typography/layout tokens. Trigger keywords: "saas landing", "marketing page", "product landing".
- `sites`: Use when the user wants to build a website: landing page, portfolio, dashboard, portal, tracker, internal tool, or game. Builds a self-contained static site (HTML/CSS/JS with optional inline data) previewable locally, with honest boundaries on deployment.
- `skill-creator`: Create new skills, modify and improve existing skills, and measure skill performance. Use when users want to create a skill from scratch, edit, or optimize an existing skill, run evals to test a skill, benchmark skill performance with variance analysis, or optimize a skill's description for better triggering accuracy.
- `skill-tree-index`: Master routing index over the consolidated skill tree (post-migration). Load when a brief could match several skills to disambiguate: which engine, which theme, which workflow. Contains the tree, routing rules, and the archive map.
- `slack-gif-creator`: Knowledge and utilities for creating animated GIFs optimized for Slack. Provides constraints, validation tools, and animation concepts. Use when users request animated GIFs for Slack like "make me a GIF of X doing Y for Slack."
- `social-cards`: Social-media card generator: 1080x1080 knowledge/quote/data cards and swipeable multi-card carousels. Platform themes in themes/: card-twitter, card-xiaohongshu, social-carousel. Pick the platform, then reproduce its example.html signature.
- `source-command-zcf-git-worktree`: 管理 Git worktree，在项目平级的 ../.zcf/项目名/ 目录下创建，支持智能默认、IDE 集成和内容迁移
- `spreadsheets`: Use when the durable output is a spreadsheet, table, or workbook: CSV, TSV, or XLSX data analysis, budgets, trackers, comparisons, or formula calculations.
- `sprite-animation`: A pixel / sprite-style animated explainer slide — full-bleed cream stage, bold display year, animated pixel-art mascot (e.g. Hanafuda card, mushroom, or 8-bit console), kinetic Japanese display type, ticking timeline ribbon. Reads like a single frame of an educational motion video — looping CSS keyframes, no JS, ready to be screen-recorded into a vertical video. Use when the brief asks for a "sprite animation", "pixel-art video", "8-bit explainer", "history of X explainer", "kinetic typograph...
- `subagent-driven-development`: Use when executing implementation plans with independent tasks in the current session
- `summarize`: Summarize or extract text/transcripts from URLs, podcasts, and local files (great fallback for “transcribe this YouTube/video”).
- `systematic-debugging`: Use when encountering any bug, test failure, or unexpected behavior, before proposing fixes
- `team-okrs`: OKR tracker page — quarter banner, three objectives with their key results as progress bars, owner avatars, status pills, and a "this quarter at a glance" sidebar. Use when the brief mentions "OKRs", "key results", "objectives", or "目标".
- `template-creator`: Use when the user asks to make a reusable template from an existing file, link, or reference, or to update a previously created personal template. Creates a template skill under the user skill root with SKILL.md plus reference assets.
- `template-skill`: Replace with description of the skill and when Claude should use it.
- `test-driven-development`: Use when implementing any feature or bugfix, before writing implementation code
- `theme-factory`: Toolkit for styling artifacts with a theme. These artifacts can be slides, docs, reportings, HTML landing pages, etc. There are 10 pre-set themes with colors/fonts that you can apply to any artifact that has been creating, or can generate a new theme on-the-fly.
- `threejs`: Three.js skills for creating 3D elements and interactive experiences in the browser — scenes, materials, controls, and post-processing.
- `tmux`: Remote-control tmux sessions for interactive CLIs by sending keystrokes and scraping pane output.
- `todo-write`: TodoWrite-driven plan that the agent commits to before generation.
- `tweaks`: Wrap any HTML artifact with a side panel of live, parameterized controls — accent color, type scale, density, motion, theme — that rewrite CSS custom properties in real time and persist to localStorage. Lets the user explore variants of a design without re-prompting the agent. Use when the brief asks for "variants", "side-by-side options", "tweak this", "let me adjust", "live knobs", or "实时调参".
- `ui-skills`: Opinionated, evolving constraints to guide agents when building interfaces. Useful for keeping output coherent across many small UI pieces.
- `univer`: Create, inspect, edit, import, export, and hand off multi-Unit .univer files through DSH tools and isolated worktrees. Use proactively for any task involving .univer files, spreadsheets or .xlsx/.csv/.tsv data, presentations or .pptx slides, .docx documents, Base databases, Board canvases, cross-Unit content, or exact Univer Facade API authoring; load this before the matching Unit skill.
- `univer-base`: Create, edit, calculate, inspect, export, and review Univer Base database Units through DSH tools and the Lite Interface. Use proactively for Base tables, fields, records, views, Formula fields, structured references, Sheet-backed external references, Base import/export, or any Base Unit task.
- `univer-board`: Create, edit, chart, inspect, and review Univer Board canvas Units through DSH tools and the Lite Interface. Use proactively for Board shapes, text, connectors, routing, images, native charts, diagrams, canvas layout, or any Board Unit task.
- `univer-cross-unit-formula`: Author, calculate, update, inspect, and verify cross-Unit formulas through DSH tools and the Lite Interface. Use proactively when a Sheet cell or formula-driven Shape in a Sheet, Doc, Slide, or Board reads a Sheet range or Base table column from another Unit in the same .univer file.
- `univer-doc`: Read, create, edit, paginate, chart, inspect, export, and review Univer Doc Units through DSH tools and the Lite Interface. Use proactively for paragraphs, rich text, lists, tasks, tables, images, charts, headers, footers, page layout, Traditional or Modern documents, docx import/export, and any Doc Unit task.
- `univer-embed`: Embed one Univer Unit inside another through DSH tools and the Lite Interface. Use proactively when a Sheet, Doc, Slide, Base, Board, dashboard, report, presentation, database, or canvas should display or interact with content from another Unit in the same .univer file.
- `univer-sheet`: Read, write, format, calculate, and verify Univer Sheet Units through DSH tools and the Lite Interface. Use proactively for spreadsheet values, formulas, ranges, tables, charts, images, formatting, validation, filters, pivots, rich text, xlsx/csv/tsv import or export, and any Sheet Unit task.
- `univer-slide`: Create, redesign, edit, inspect, lint, export, and review Univer Slide Units through DSH tools and the Lite Interface. Use proactively for presentations, slide decks, pages, SVG-authored layouts, shapes, text, images, tables, charts, transitions, pptx import/export, or any request whose deliverable is a presentation; generated pages should use univer_compile_svg and every changed page should use univer_lint.
- `using-git-worktrees`: Use when starting feature work that needs isolation from current workspace or before executing implementation plans - ensures an isolated workspace exists via native tools or git worktree fallback
- `using-superpowers`: Use when starting any conversation - establishes how to find and use skills, requiring skill invocation before ANY response including clarifying questions
- `venice-audio-speech`: Text-to-speech models, voices, formats, and streaming via Venice.ai. Useful for narration, voiceover, and conversational agent voices.
- `verification-before-completion`: Use when about to claim work is complete, fixed, or passing, before committing or creating PRs - requires running verification commands and confirming output before making any success claims; evidence before assertions always
- `video-shortform`: Short-form video generation skill — 3-10 second clips for product reveals, motion teasers, ambient loops. Defaults to Seedance 2 but works the same with Kling 3 / 4, Veo 3 or Sora 2. Output is one MP4 saved to the project folder. When the workspace also ships an interactive-video / hyperframes skill, prefer composing several short shots into a single timeline rather than one long monolithic clip.
- `visualize`: Use when the user wants charts, graphs, dashboards, or data visualizations from tabular or JSON data. Builds self-contained HTML with inline SVG/Canvas charts previewable in the right sidebar, or exports data-summary tables.
- `weather`: Get current weather and forecasts (no API key required).
- `web-artifacts-builder`: Suite of tools for creating elaborate, multi-component claude.ai HTML artifacts using modern frontend web technologies (React, Tailwind CSS, shadcn/ui). Use for complex artifacts requiring state management, routing, or shadcn/ui components - not for simple single-file HTML/JSX artifacts.
- `web-prototype`: General-purpose desktop web prototype. Single self-contained HTML file built by copying the seed `assets/template.html` and pasting section layouts from `references/layouts.md`. Default for any landing / marketing / docs / SaaS page when no more specific skill matches.
- `webapp-testing`: Toolkit for interacting with and testing local web applications using Playwright. Supports verifying frontend functionality, debugging UI behavior, capturing browser screenshots, and viewing browser logs.
- `webgl-experience`: A full-screen, real-time WebGL/WebGL2 experience — animated shaders, 3D scenes, generative visuals, particle fields — rendered live on the GPU with a typographic overlay. Produced as a single self-contained `index.html`. Use when the brief asks for a "WebGL", "shader", "3D", "generative", "GPU", "interactive canvas", "hero animation", or "real-time visual" experience. OpenDesign serves this in powered-preview mode so the GPU stack actually runs.
- `wireframe-annotated`: An annotated / redline lo-fi wireframe — a desktop landing/marketing page drawn as flat greyboxes inside a browser chrome frame, overlaid with numbered annotation pins (①②③④⑤) in a single accent color, paired with a right-hand SPEC PANEL that lists each numbered pin with a short engineering / UX note. This is the "wireframe + redline spec" style — clean, flat, low-fidelity, NOT hand-drawn. Use when the brief asks for "annotated wireframe", "redline wireframe", "wireframe with spec", "lo-fi la...
- `worker-visualizer`: A real-time data/particle/simulation visualizer whose heavy compute runs in a Web Worker (off the main thread), optionally sharing memory with the UI via SharedArrayBuffer, and renders to a canvas at 60fps. Produced as a single self-contained `index.html`. Use when the brief asks for a "web worker", "simulation", "particle system", "physics", "off-main-thread", "fractal", "real-time compute", or "audio/data visualizer". OpenDesign serves this in powered-preview mode so Workers and SharedArray...
- `workflow-one`: 用 workflow_* 工具操作本工作区的节点式工作流：查列表/看详情/发起运行并跟踪进度/修改图/管理（新建、复制、改名、删除）。适合「帮我跑一下某工作流」「有哪些工作流」「现在在跑什么」「把某工作流的某节点改一下」这类诉求。
- `writing-plans`: Use when you have a spec or requirements for a multi-step task, before touching code
- `writing-skills`: Use when creating new skills, editing existing skills, or verifying skills work before deployment
- `xlsx`: Use this skill any time a spreadsheet file is the primary input or output. This means any task where the user wants to: open, read, edit, or fix an existing .xlsx, .xlsm, .xltx, .csv, or .tsv file (e.g., adding columns, computing formulas, formatting, charting, cleaning messy data); create a new spreadsheet from scratch or from other data sources; or convert between tabular file formats. Trigger especially when the user references a spreadsheet file by name or path — even casually (like "the ...
</available_skills>

If the user names a skill, or the task clearly matches a skill's description, call the `skill` tool with the exact skill name before taking task actions. Load all applicable skills, then follow their full instructions. This catalog contains summaries only; do not infer or follow a skill's instructions until it has been loaded.
A user may also invoke a skill directly; its <skill_content> block then appears in this conversation. Follow it, and do not call the `skill` tool again for that skill.
</system-reminder>

### 1791215801283 user/message
Time sampled while preparing turn 1, step 1: 2026-10-05T23:56:41+08:00[Asia/Shanghai]
Browser time zone for this request: unavailable. Ask the user to clarify otherwise-unqualified dates and times.
Elapsed since the preceding model-visible message: unavailable.

### 1791215804326 assistant/message
I'll start by inventorying the target files, then read them systematically.

### 1791215814566 assistant/message
All 23 root scripts + 5 plans confirmed. Reading the small scripts first.

### 1791215817816 assistant/message

Now the medium-sized launcher scripts.

### 1791215821948 assistant/message

Several files are GBK-encoded (not UTF-8). Re-reading them with codepage 936.

### 1791215833448 assistant/message


Now extracting structure from the large files. Starting with the 68KB menu script.

### 1791215853813 assistant/message



Now the two large build scripts and flash-assets.

### 1791215946175 assistant/message
只读通读已完成，报告已发给父会话（session-9c303005）。以下是同一份报告。

## ① 已读清单（均在 `C:\AITOY\`，字节）

根目录 23 支全部逐行读过：[ESP-Spot测试菜单.bat](ESP-Spot测试菜单.bat) 68655 / [build-test-profile.bat](build-test-profile.bat) 47813 / [build-test-sens.bat](build-test-sens.bat) 25508 / [flash-assets.bat](flash-assets.bat) 15263 / [build-test.bat](build-test.bat) 7235 / [capture-serial.ps1](capture-serial.ps1) 4361 / [check-com-port.ps1](check-com-port.ps1) 3483 / [build-console.bat](build-console.bat) 3435 / [build-lang-en.bat](build-lang-en.bat) 3003 / [flash-idf55.bat](flash-idf55.bat) 2103 / [make-delivery-all.bat](make-delivery-all.bat) 1771 / [flash-when-ready.bat](flash-when-ready.bat) 1650 / [install-vendored.bat](install-vendored.bat) 1544 / [fetch-idf55-submodules.sh](fetch-idf55-submodules.sh) 1412 / [esp-idf-cmd.bat](esp-idf-cmd.bat) 1258 / [monitor-idf55.bat](monitor-idf55.bat) 1230 / [rebuild-idf55.bat](rebuild-idf55.bat) 858 / [build-adf-example.bat](build-adf-example.bat) 779 / [build-idf55.bat](build-idf55.bat) 593 / [install-idf55.bat](install-idf55.bat) 543 / [doll-test-21.bat](doll-test-21.bat) 279 / [list-ports.ps1](list-ports.ps1) 104；[doll-test-21.ps1](doll-test-21.ps1) 20998（385 行全读）。
[.zcode\plans](.zcode/plans/)：[6582](.zcode/plans/plan-sess_025b84fa-5c34-4a73-9083-f2f3230fcef7.md) / [6238](.zcode/plans/plan-sess_5075dfb3-31c9-44db-b9e7-05ec259d7f02.md) / [5699](.zcode/plans/plan-sess_96a16a15-540f-423d-96d9-51fcb5546d9e.md) / [4691](.zcode/plans/plan-sess_9b71e102-9691-46a1-a555-ae201c733867.md) / [3932](.zcode/plans/plan-sess_fd09ca92-4dac-4a9d-9f63-9d2bae630de7.md)。

## ② 逐支一句话

- [ESP-Spot测试菜单.bat](ESP-Spot测试菜单.bat)：16 项总入口（:98-159）；1 备料→prep-group / 2 火山连通 / 3 sweep_variants / 4 doll-test-21 / 5 只烧资源包 / 6 音色试听 / 7 BGM 试听 / 8 起服务器 / 9 打包 / 10 重生成音色 / 11 交付件 / 12 音色矩阵 / 13 串口诊断 7 子项 / 14 触摸读数 / 15 产品档整机测试 / 16 灵敏度验收。**风险：15 真烧固件+包**，受 MAC 闸门保护。
- [build-test-profile.bat](build-test-profile.bat)：一产品一固件，档位真源 `tools\touch-profiles.txt`（13 列）；11 条编后自检；:82 明示绝不 erase-flash。
- [build-test-sens.bat](build-test-sens.bat)：灵敏度档位固件（v1b/v1/v2/v2s/base/custom/旧 2·3·4）；5 条自检；不碰 `build-test\` 与 4 份生产 sdkconfig。
- [build-test.bat](build-test.bat)：触摸映射固件（IO13 肚/IO14 脖/IO3 鼻/IO9 帽/IO7 音乐）；两处 findstr 自检；仅 flash 路径有 MAC 闸门。
- [build-console.bat](build-console.bat)：自建智控台 cn/en 两变体；**无 MAC 闸门**。 [build-lang-en.bat](build-lang-en.bat)：英文唤醒变体，语言必须与语音包一致。
- [build-idf55.bat](build-idf55.bat) / [rebuild-idf55.bat](rebuild-idf55.bat)：通用 5.5 构建，前者含 `set-target`（清 sdkconfig），后者刻意不设。
- [monitor-idf55.bat](monitor-idf55.bat) / [flash-idf55.bat](flash-idf55.bat) / [flash-when-ready.bat](flash-when-ready.bat)：监视 / 增量烧 app 分区（先杀残留 idf_monitor）/ 深睡板每 2s 重认口、醒来即烧。
- [install-idf55.bat](install-idf55.bat)：联网装工具链。 [install-vendored.bat](install-vendored.bat)：**唯一会 move 文件**的脚本（audio_board、tone_stream.c 被改成 .adf-orig）。
- [esp-idf-cmd.bat](esp-idf-cmd.bat)、[build-adf-example.bat](build-adf-example.bat)、[make-delivery-all.bat](make-delivery-all.bat)：开 v6.1 CMD / 编 ADF 例子 / 三语交付包+zip（失败时不覆盖旧包）。
- [flash-assets.bat](flash-assets.bat)：只写 assets @0x800000（约 1 分钟），以 esptool「Hash of data verified」为唯一判据；烧完改云端 `ai_device.agent_id`，MAC 三级解析，认不到只跳过绑定。
- [doll-test-21.ps1](doll-test-21.ps1)：135 套验收＝烧包→抓 18s 日志→两条自动判据→人工 O/F/S→CSV。
- [capture-serial.ps1](capture-serial.ps1)、[check-com-port.ps1](check-com-port.ps1)、[list-ports.ps1](list-ports.ps1)：全部只读。 [fetch-idf55-submodules.sh](fetch-idf55-submodules.sh)：11 个子模块 URL 改指 github 后 depth1 拉取。

## ③ 关键数字与约定

端口一律 `tools\find-com-port.ps1`（唯一实现），显式 COMx 优先；MAC 走 `tools\find-board-mac.ps1`。受保护板 **d0:cf:13:31:64:4c**（`AITOY_ALLOW_PROTECTED=1` 可越）。双工具链：生产 v6.1，测试/ADF v5.5。真源 `voices.json` / `touch-profiles.txt` / `touch-levels.txt`（菜单写 `_tmp\` 中转）。assets @**0x800000**（8MB），`packs\<role>-<lang>-assets.bin`。云端容器 `xiaozhi-esp32-server-db`、库 `xiaozhi_esp32_server`、root/REDACTED、`agent_id=ag_<role>_<lang>`。.bat 必须 **GBK+CRLF**。

## ④ 未读/跳过

无整份未读；build-test-profile.bat、build-test-sens.bat 与 65KB 菜单的非入口分支按契约只 grep 抽结构。未执行任何脚本。

## ⑤ 矛盾/风险/重复/死脚本

1. **角色数三处不一致**：[flash-assets.bat:286](flash-assets.bat) 写「15 个角色」，[doll-test-21.ps1:2](doll-test-21.ps1) 与菜单头写 45×3=135，[最新 plan](.zcode/plans/plan-sess_9b71e102-9691-46a1-a555-ae201c733867.md) 写 50 角色/150 套。
2. **疑似死引用**：[flash-idf55.bat:4](flash-idf55.bat) 提到 `run-test.bat`，根目录不存在。
3. **近重复**：两支 idf55 只差 set-target；build-console 与 build-test-profile 都产 console-* 固件，后者自检更全。
4. **风险**：build-console 无受保护 MAC 闸门；install-vendored 重跑会叠 `.adf-orig`；make-delivery-all 用 `Remove-Item $zip -Force`。
5. 全仓**未见 erase-flash**；真实破坏面只有 install-vendored 的 move 与两处 `write_flash`。
6. [plan fd09ca92](.zcode/plans/plan-sess_fd09ca92-4dac-4a9d-9f63-9d2bae630de7.md) 的静默降级坑（新增 Kconfig 不写进既有 sdkconfig → 编译期删通道、只打 INFO）建议加 grep 预检。
7. [doll-test-21.ps1:271-281](doll-test-21.ps1) 默认不刷回生产包（有意），跑完板上残留测试包。

**plan 状态**：另四份均为已定稿计划、无勾选标记；fd09ca92 是唯一带根因结论+分阶段修复的，阶段 A/C 属待办。