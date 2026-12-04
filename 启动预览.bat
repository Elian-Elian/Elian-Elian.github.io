@echo off
chcp 65001 >nul
cd /d "%~dp0"
echo 正在启动 ElianNotes 本地预览服务：http://localhost:8000
echo 关闭此窗口即可停止预览服务。
start "" http://localhost:8000
python -m http.server 8000
