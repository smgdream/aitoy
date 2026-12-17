# Odyink

[English](README.md) | [简体中文](README.zh-CN.md)

Odyink is a document-library manager and reader composed of two standalone programs:

- **Odyink Server**: manages a local document library, including importing, renaming, deleting, searching, and browsing documents.
- **Odyink Client**: downloads the index from a configured website and downloads documents on demand for reading.

Author: smgdream and LLM  
LLM: DeepSeek flash v4.1 1214

The project provides two user interfaces:

- **GUI (default)**: SDL3 + OpenGL3 + Dear ImGui docking branch.
- **TUI**: kept in each application directory and built with `make tui`.

## Interface

The graphical interface uses the default theme of the ImGui docking branch. It builds a default docking layout on first launch and supports manual layout changes.

### Server

- Document list and title search
- Import, rename, and delete documents
- Drag a file onto the Source path field in the Import window to fill it
- View document contents
- Edit documents
- Run executable documents and show their output in a modal window
- Install and reinstall
- View logs
- About and reset layout

### Client

- Asynchronously download `index.dat` from the website
- Document list and title search
- Download a document in the background when selected and display it in the interface
- Run executable documents and show their output in a modal window
- Refresh the index
- Change website
- Uninstall
- Help, about, and reset layout

## Directory Layout

```text
.
├── CMakeLists.txt          # GUI build entry point
├── Makefile                # Optional convenience targets for GUI and TUI
├── VERSION                 # Application version read at build time
├── gui/
│   ├── common.h            # SDL3/ImGui shell, dockspace, output capture
│   ├── common.cpp
│   ├── server.cpp          # Server GUI
│   └── client.cpp          # Client GUI
├── libody/                 # Shared logic library for server and client
├── third_party/
│   ├── imgui/              # ImGui 1.93.1 docking branch
│   └── SDL3/               # SDL3 3.4.22 source
├── tui/
│   ├── server/
│   │   ├── Makefile
│   │   ├── command/            # Legacy TUI
│   │   ├── fileop/
│   │   ├── opendoc/
│   │   └── options/
│   └── client/
│       ├── Makefile
│       ├── command/            # Legacy TUI
│       ├── fileop/
│       ├── opendoc/
│       └── options/
```

The top-level `libody/` directory is shared by both applications.

## Building

### Requirements

- CMake 3.24 or newer
- Ninja
- A C compiler and a C++17 compiler
- OpenGL 3.3 and its development libraries
- Linux: X11/Wayland development packages (detected while building SDL3)
- `wget` for client downloads

SDL3 and ImGui are built from the sources in `third_party/`; a system SDL3 installation is not required.

The application version is read from the top-level [`VERSION`](VERSION) file and passed to the TUI and GUI sources as the compile-time `ODYINK_VERSION` macro.

### Top-Level Build Targets

The top-level Makefile provides these targets:

- `make` or `make gui`: build both GUI applications (default)
- `make tui`: build both legacy TUI applications
- `make clean`: remove all build outputs

Use `make help` to list them. The default target builds the GUI only; the TUI is built separately with `make tui`.

### GUI Build

Build both GUI applications:

```bash
make
```

Or build one application at a time:

```bash
cd tui/server
make
```

```bash
cd tui/client
make
```

In an application directory, the default `make` target builds that application's GUI. The GUI executables are written into `build/server` and `build/client`:

- `build/server/OdyinkServerGUI`
- `build/client/OdyinkClientGUI`

CMake intermediate files are placed in the top-level `build/` directory.

### TUI Build

Build both legacy TUI applications from the repository root:

```bash
make tui
```

Or build one application at a time:

```bash
cd tui/server
make tui
```

```bash
cd tui/client
make tui
```

The TUI executables are also written into `build/server` and `build/client`:

- `build/server/OdyinkServer`
- `build/client/OdyinkClient`

Clean build outputs:

```bash
make clean
```

You can also run `make clean` inside an individual application directory.

## Running

The executables live under `build/`, but runtime data (`ody.conf`, `odydata`, and the ImGui `.ini` files) is still created in the launch directory. Run the server and client from separate application directories so their runtime data stays separate:

```bash
cd tui/server
../../build/server/OdyinkServerGUI
```

```bash
cd tui/client
../../build/client/OdyinkClientGUI
```

On first launch, if `ody.conf` does not exist, the GUI displays an installation screen.

ImGui saves the docking layout automatically:

- Server: `.odyink_server_ui.ini`
- Client: `.odyink_client_ui.ini`

## Configuration

The configuration file is `ody.conf` in the launch directory.

### Server

```ini
datapath=./odydata/
editor=gedit
```

### Client

```ini
datapath=./odydata/
website=https://ody.ink/odydata
```

`editor` is the command used by the server's Edit action. The document path is appended to it. If omitted, it defaults to `gedit` on Linux and `notepad.exe` on Windows. The value may include command-line arguments.

The server GUI setup/reinstall windows and the server TUI installer provide an Editor field or page. Leaving it empty uses the system default. Client installations do not write the editor setting.

The data directory layout is:

```text
odydata/
├── index.dat
├── doc/
│   └── <id>.<type>
└── odyink.log
```

The client downloads `index.dat` into its own data directory and downloads `doc/<id>.<type>` when a document is opened.

## Local Testing

[`local.py`](local.py) in the repository root is a static HTTP server that binds only to `127.0.0.1`. It can serve a server data directory as a test website:

```bash
./local.py --port 8000 tui/server/odydata
```

Then use the following address when installing or changing the website in the client:

```text
http://127.0.0.1:8000
```

## The libody Logic Layer

The top-level `libody/` directory contains the shared business logic. Both the server and client, through their GUI and TUI frontends, call the same API:

| Module | Purpose |
| --- | --- |
| `lap/` | Index data structure, add/remove/query operations, loading and saving |
| `ocfg/` | Configuration parsing and saving |
| `store/` | Library initialization, importing, deleting, renaming, and saving |
| `network/` | Index/document downloads, cache cleanup, and website switching |
| `query/` | Search, full traversal, and pagination navigation |
| `document/` | Document type detection, path generation, execution/editing, and previous/next document |
| `process/` | Path handling, string utilities, time, and other helpers |
| `fileop/` | File I/O and logging |

The TUI Makefiles link `../../libody/libody.a`; the GUI CMake build compiles the same sources once into a shared static target. The GUI calls these C APIs from C++. The shared `libody.h` includes `extern "C"` guards.

## Notes

- The current GUI labels are in English.
- Document import uses a source-path text field. Files can be dragged onto the Source path field in the Import dialog to fill it; drops elsewhere are ignored, and no native file picker is used.
- Editing documents uses the command configured by `editor` in `ody.conf` (default: `gedit` on Linux, `notepad.exe` on Windows).
- Document execution uses libody's existing compile/run logic. The GUI captures stdout/stderr and shows it in a modal window.
- Client network requests run on background threads, so the interface does not block while downloading.
- The current build and runtime verification environment is Linux. SDL3/ImGui are cross-platform, but other platforms have not yet been verified.

## License

MIT License
