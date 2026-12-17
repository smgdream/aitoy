# Odyink

[English](README.md) | [简体中文](README.zh-CN.md)

Odyink 是一个文档库管理与阅读工具，由两个独立程序组成：

- **Odyink Server**：管理本地文档库，支持导入、改名、删除、搜索和浏览文档。
- **Odyink Client**：从配置的网站下载索引，按需下载并阅读文档。

Author: smgdream and LLM  
LLM: DeepSeek flash v4.1 1214

项目提供两种界面：

- **ImGui 图形界面（默认）**：SDL3 + OpenGL3 + Dear ImGui docking 分支。
- **旧 TUI（可选）**：保留在应用目录中，可通过 `make tui` 构建。

## 界面

图形界面使用 ImGui docking 分支的默认主题，首次运行时自动生成 docking 布局，并支持手动调整布局。

### 服务端

- 文档列表、标题搜索
- 导入、改名、删除文档
- 将文件拖到 Import 窗口的 Source path 输入框中自动填写路径
- 查看文档内容
- 编辑文档
- 运行可执行文档，输出显示在弹窗中
- 安装、重新安装
- 日志查看
- 关于、重置布局

### 客户端

- 从网站异步下载 `index.dat`
- 文档列表、标题搜索
- 点击文档后后台下载，并在界面中显示内容
- 运行可执行文档，输出显示在弹窗中
- 刷新索引
- 更改网站
- 卸载
- 帮助、关于、重置布局

## 目录结构

```text
.
├── CMakeLists.txt          # GUI 构建入口
├── Makefile                # 可选：统一构建 GUI 或 TUI
├── VERSION                 # 构建时读取的应用版本
├── gui/
│   ├── common.h            # SDL3/ImGui 窗口、Dockspace、输出捕获
│   ├── common.cpp
│   ├── server.cpp          # 服务端 GUI
│   └── client.cpp          # 客户端 GUI
├── libody/                 # 服务端和客户端共用的逻辑库
├── third_party/
│   ├── imgui/              # ImGui 1.93.1 docking 分支
│   └── SDL3/               # SDL3 3.4.22 源码
├── tui/
│   ├── server/
│   │   ├── Makefile
│   │   ├── command/            # 旧 TUI
│   │   ├── fileop/
│   │   ├── opendoc/
│   │   └── options/
│   └── client/
│       ├── Makefile
│       ├── command/            # 旧 TUI
│       ├── fileop/
│       ├── opendoc/
│       └── options/
```

根目录的 `libody/` 由服务端和客户端共用。

## 构建

### 依赖

- CMake 3.24 或更高版本
- Ninja
- C 编译器、C++17 编译器
- OpenGL 3.3 及开发库
- Linux 下需要 X11/Wayland 开发包（SDL3 构建时检测）
- 客户端下载依赖系统中的 `wget`

SDL3 和 ImGui 从 `third_party/` 中的源码构建，不要求系统预先安装 SDL3。

应用版本在编译时从顶层的 [`VERSION`](VERSION) 文件读取，并以编译宏 `ODYINK_VERSION` 传给 TUI 和 GUI 源文件。

### 顶层构建目标

顶层 Makefile 提供以下目标：

- `make` 或 `make gui`：构建两个 GUI 应用（默认）
- `make tui`：构建两个旧 TUI 应用
- `make clean`：清理所有构建产物

使用 `make help` 可以查看这些目标。默认目标只构建 GUI；TUI 需要通过 `make tui` 单独构建。

### GUI 构建

构建两个 GUI 应用：

```bash
make
```

也可以只构建某个应用：

```bash
cd tui/server
make
```

```bash
cd tui/client
make
```

应用目录中的 `make` 默认构建对应 GUI；构建产物放入 `build/server` 和 `build/client`：

- `build/server/OdyinkServerGUI`
- `build/client/OdyinkClientGUI`

CMake 的中间文件位于顶层 `build/` 目录。

### TUI 构建

在项目根目录一次构建两端旧 TUI：

```bash
make tui
```

也可以只构建某个应用：

```bash
cd tui/server
make tui
```

```bash
cd tui/client
make tui
```

TUI 构建产物同样放入 `build/server` 和 `build/client`：

- `build/server/OdyinkServer`
- `build/client/OdyinkClient`

清理构建产物：

```bash
make clean
```

应用目录下也可以单独执行 `make clean`。

## 运行

可执行文件位于 `build/` 下，但运行时数据（`ody.conf`、`odydata` 和 ImGui `.ini` 文件）仍创建在启动目录。请分别从不同的应用目录启动服务端和客户端，避免运行时数据混用：

```bash
cd tui/server
../../build/server/OdyinkServerGUI
```

```bash
cd tui/client
../../build/client/OdyinkClientGUI
```

首次启动且没有 `ody.conf` 时，GUI 会显示安装界面。

界面布局由 ImGui 自动保存：

- 服务端：`.odyink_server_ui.ini`
- 客户端：`.odyink_client_ui.ini`

## 配置

配置文件为启动目录下的 `ody.conf`。

### 服务端

```ini
datapath=./odydata/
editor=gedit
```

### 客户端

```ini
datapath=./odydata/
website=https://ody.ink/odydata
editor=gedit
```

`editor` 是服务端编辑文档时使用的命令，文档路径会追加在命令之后。未配置时 Linux 默认使用 `gedit`，Windows 默认使用 `notepad.exe`。该值可以包含命令行参数。

GUI 的安装/重装窗口和 TUI 安装向导都提供 Editor 输入框或页面；留空即使用系统默认编辑器。

数据目录结构：

```text
odydata/
├── index.dat
├── doc/
│   └── <id>.<type>
└── odyink.log
```

客户端会下载 `index.dat` 到自己的数据目录，并在打开文档时下载对应的 `doc/<id>.<type>`。

## 本地测试

项目根目录的 [`local.py`](local.py) 是一个只监听 `127.0.0.1` 的静态 HTTP 服务，可以把服务端数据目录作为测试站点：

```bash
./local.py --port 8000 tui/server/odydata
```

然后在客户端安装或更改网站时填写：

```text
http://127.0.0.1:8000
```

## 逻辑层 libody

根目录的 `libody/` 集中存放业务逻辑，服务端和客户端的 GUI、TUI 都调用同一套接口：

| 模块 | 内容 |
| --- | --- |
| `lap/` | 索引数据结构、增删查、加载/保存 |
| `ocfg/` | 配置解析和保存 |
| `store/` | 文档库初始化、导入、删除、改名、保存 |
| `network/` | 索引/文档下载、缓存清理、网站切换 |
| `query/` | 搜索、全量遍历、分页导航 |
| `document/` | 文档类型判断、路径生成、运行/编辑、上一篇/下一篇 |
| `process/` | 路径处理、字符串、时间等工具 |
| `fileop/` | 文件读写和日志 |

TUI 的 Makefile 链接 `../../libody/libody.a`；GUI 的 CMake 构建把同一份源码编译为一个共享静态库。GUI 通过 C++ 调用这些 C 接口，共享的 `libody.h` 已加入 `extern "C"` 兼容。

## 说明

- 当前图形界面标签使用英文。
- 导入文档使用源文件路径输入框；可将文件拖到 Import 窗口的 Source path 输入框中自动填写路径，拖到其他位置不会生效，也没有接入系统原生文件选择器。
- 编辑文档使用 `ody.conf` 中 `editor` 配置的命令（默认 Linux 为 `gedit`，Windows 为 `notepad.exe`）。
- 运行文档使用 libody 现有的编译/执行逻辑，GUI 会捕获并显示 stdout/stderr。
- 客户端网络请求由后台线程执行，界面不会在下载期间阻塞。
- 当前构建和运行验证环境为 Linux；SDL3/ImGui 本身支持其他平台，但尚未做跨平台验证。

## License

MIT License
