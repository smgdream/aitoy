# Odyink

[English](README.md) | [简体中文](README.zh-CN.md)

Odyink is a document-library manager and reader composed of two standalone programs:

- **Odyink Server**: manages a local document library, including importing, renaming, deleting, searching, and browsing documents.
- **Odyink Client**: downloads the index from a configured website and downloads documents on demand for reading.

Current version: `0.6.2b`.

Author: smgdream and LLM
LLM: DeepSeek flash v4.1 1214

The project provides two user interfaces:

- **ImGui GUI (default)**: SDL3 + OpenGL3 + Dear ImGui docking branch.
- **Legacy character interface (CUI, optional)**: kept in each application directory and built with `make cui`.

## Interface

The graphical interface uses the default theme of the ImGui docking branch. It builds a default docking layout on first launch and supports manual layout changes.

### Server

- Document list and title search
- Import, rename, and delete documents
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
├── Makefile                # Optional convenience targets for GUI and CUI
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
│   │   ├── command/            # Legacy CUI
│   │   ├── fileop/
│   │   ├── opendoc/
│   │   └── options/
│   └── client/
│       ├── Makefile
│       ├── command/            # Legacy CUI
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

### Default Build: GUI

Build both GUIs from the repository root:

```bash
make
```

Use `make help` to list the available top-level targets.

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

### Optional Build: Legacy CUI

```bash
cd tui/server && make cui   # builds OdyinkServer
cd tui/client && make cui   # builds OdyinkClient
```

Or build both CUIs from the repository root:

```bash
make cui
```

The CUI executables are also written into `build/server` and `build/client`:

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
```

### Client

```ini
datapath=./odydata/
website=https://ody.ink/odydata
```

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

The top-level `libody/` directory contains the shared business logic. Both the server and client, through their GUI and CUI frontends, call the same API:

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

The CUI Makefiles link `../../libody/libody.a`; the GUI CMake build compiles the same sources once into a shared static target. The GUI calls these C APIs from C++. The shared `libody.h` includes `extern "C"` guards.

## Notes

- The current GUI labels are in English.
- Document import currently uses a source-path text field rather than a native file picker.
- Editing documents still delegates to libody's external-editor logic (`gedit` on Linux, `notepad.exe` on Windows).
- Document execution uses libody's existing compile/run logic. The GUI captures stdout/stderr and shows it in a modal window.
- Client network requests run on background threads, so the interface does not block while downloading.
- The current build and runtime verification environment is Linux. SDL3/ImGui are cross-platform, but other platforms have not yet been verified.

## License

MIT License
