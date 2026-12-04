# 免费部署到 GitHub Pages

因为本站是**纯静态网页（无需构建打包）**，上线到 GitHub Pages 只需要 3 分钟。

## 第一步：创建 GitHub 仓库

1. 登录 [GitHub](https://github.com/)，点击右上角 **+** → **New repository**。
2. 仓库名可以填 `elian-notes`（或者填 `<你的用户名>.github.io` 直接作为主站），选择 **Public**，点击创建。

## 第二步：把本地代码推送到 GitHub

在项目根目录运行：

```bash
git init
git add .
git commit -m "init elian-notes"
git branch -M main
git remote add origin https://github.com/<你的用户名>/<仓库名>.git
git push -u origin main
```

## 第三步：开启 GitHub Pages

1. 进入仓库的 **Settings** → 左侧 **Pages**。
2. 在 **Build and deployment** → **Source** 选择 **Deploy from a branch**。
3. **Branch** 选择 `main`，目录选择 `/ (root)`，点击 **Save**。
4. 等待 1~2 分钟，刷新页面即可看到你的在线访问地址：
   `https://<你的用户名>.github.io/<仓库名>/`

## 以后怎么更新笔记？

平时写完新笔记后，只需要执行：

```bash
git add .
git commit -m "add notes"
git push
```

GitHub Pages 会在几十秒内自动更新你的网站。
