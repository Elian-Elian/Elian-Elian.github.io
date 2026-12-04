# ElianNotes · 纯静态个人知识库

基于纯 HTML + CSS + 原生 ES Module JS + `marked` + `KaTeX` + `highlight.js` 构建的轻量文档站，风格简洁，无需编译打包。

## 本地预览

在当前目录下任选一种方式启动本地静态服务：

```bash
# 方式 1：Python（推荐）
python -m http.server 8000

# 方式 2：Node.js
npx serve .
```

然后浏览器访问 `http://localhost:8000`。

## 目录结构

```text
ElianNotes/
├── index.html                 # 首页
├── docs.html                  # 三栏文档阅读器
├── assets/
│   ├── css/
│   │   ├── main.css           # 布局、主题色与响应式样式
│   │   └── markdown.css       # Markdown 正文、代码、表格排版
│   └── js/
│       ├── theme.js           # 明暗主题切换
│       └── docs.js            # 目录加载、Markdown/KaTeX 渲染、大纲、搜索
└── docs/
    ├── sections.json          # 顶栏板块与左侧多级折叠目录配置
    ├── intro.md               # 欢迎页
    ├── guide/                 # 使用与部署指南
    └── notes/                 # 你的学习笔记目录
```

## 新增笔记

1. 在 `docs/` 下新建 `.md` 文件。
2. 在 `docs/sections.json` 中对应板块添加一条 `{ "title": "...", "path": "..." }` 即可。
