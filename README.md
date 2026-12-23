# ProbablyStolenMod v1.4.3

面向单机游戏 **《深空当铺：可能是偷的》（*Probably Stolen*）** 的实时 Unity Mono 暗色玻璃叠加层修改器。

- **纯单机离线工具**，零修改游戏目录（不触碰游戏自带 `Mods\` 文件夹）。
- **实时生效**：全部调用运行在 Unity 主线程，修改立即反映在游戏中，无需重启或读档。
- **独立单文件**：`dist\ProbablyStolenMod.exe`（静态链接，零外部 MinGW DLL 依赖），同时已接入 `ModHub` 聚合启动器。

## 快捷键
- `INSERT`：展开 / 收起修改器菜单（菜单内拦截鼠标点击与滚轮，菜单外正常操作游戏）
- `Ctrl+F`：快速聚焦 **全局功能搜索**（支持中文 / 繁体 / 英文 / 拼音 / 首字母 / 模糊与拼写容错，回车或点击直达目标页）
- `Ctrl+V`：在任意搜索框或改名框内粘贴剪贴板 Unicode 文本；**全图鉴刷物** 内置全量离线拼音引擎（全拼 / 首字母 / `v→u` / 多词混搜如 `liangtong`、`100 lt`、`lvding`）
- `END`：安全卸载修改器并自动还原已改写状态（含游戏流速）
- 其余 8 个高频动作快捷键可在菜单 **「调试系统 -> 全局快捷键」** 中自定义（`DEL` / `BACKSPACE` 清除）

## 使用方式
1. 启动《深空当铺：可能是偷的》并进入存档。
2. 运行 `dist\ProbablyStolenMod.exe`（或从 `ModHub.exe` 中启动）。
3. 按 `INSERT` 呼出菜单；左上顶部栏可拖动，右上 `[ 简 | 繁 | EN ]` 实时切换三语。
4. 配置文件位于 `%APPDATA%\ProbablyStolenMod\config.ini`，启动时默认关闭所有主动改写开关以保安全。

## 构建与打包（MinGW-w64 + Python 3.12）
```powershell
# 编译 DLL 与启动器（零警告全静态）
& 'D:\Program Files\mingw64\bin\g++.exe' -std=c++17 -O2 -Wall -Wextra -shared -static -o build/ProbablyStolenMod.dll src/mod/mod.cpp -lgdiplus -lgdi32 -luser32 -lole32 -lpsapi
& 'D:\Program Files\mingw64\bin\g++.exe' -std=c++17 -O2 -Wall -Wextra -static -o build/stub.exe src/launcher/launcher.cpp -lshell32 -ladvapi32

# 打包单文件并同步 ModHub
python tools/pack.py
```

详见 [CHANGELOG.md](CHANGELOG.md)。
