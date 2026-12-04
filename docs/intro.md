# 欢迎使用 ElianNotes

这是一个极简、零打包的纯静态个人文档网站，架构与 LocoWiki 类似：浏览器直接读取 `.md` 文件并渲染，内置 **三栏布局、右侧大纲联动、站内搜索、KaTeX 数学公式、代码高亮、明暗主题切换**。

## 如何添加一篇新笔记？

只需要 **2 步**：

1. 在 `docs/` 目录下新建一个 Markdown 文件，例如 `docs/notes/my-first-note.md`。
2. 打开 `docs/sections.json`，在对应板块和分组里加一行：

```json
{ "title": "我的第一篇笔记", "path": "notes/my-first-note.md" }
```

刷新浏览器就能立刻看到，不需要编译或打包。

## 怎么让 AI 帮你写笔记？

直接把你的课堂讲义、PDF、代码、网页链接或零散想法发给 AI，并说：

> “帮我把这份资料整理成结构化的 Markdown 笔记，放到 `docs/` 下，并更新 `docs/sections.json`。”

## 推荐阅读

- [Markdown 与公式示例](guide/markdown-syntax.md)
- [免费部署到 GitHub Pages](guide/deploy.md)
- [示例笔记：线性代数与控制基础](notes/sample-note.md)
