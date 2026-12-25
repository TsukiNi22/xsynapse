# xsynapse

> [!TIP]
> Documentation [TsukiNi22/xsynapse](https://tsukini22.github.io/xsynapse/docs/) (v1.0.0).

Knowledge vault of linked notes, for people and AI agents, at low token cost.

> [!NOTE]
> In development: nothing is released yet.

### Table of Contents
 - [Features](#features)
 - [Dependencies](#dependencies)
 - [Packages](#packages)
 - [Quick Setup 1 (All)](#quick-setup---1-all)
 - [Quick Setup 2 (Limited)](#quick-setup---2-limited)
 - [Quick Setup 3 (Windows)](#quick-setup---3-windows)
 - [Usage](#usage)
 - [Unit tests](#unit-tests)
 - [Workflows/Release](#workflowsrelease)
 - [License](#license)

## Features
- **Notes:** plain text files, short facts and details kept apart
- **Search:** words, regex, typos, ranking and meaning with a local model
- **AI:** MCP server of 5 tools, nothing read is sent twice
- **Interfaces:** Qt window, terminal, web page, Android application, 2D / 3D graph
- **Rights:** `read`, `add`, `edit` or `admin` per agent, vault and device
- **Data:** Obsidian import and export, git sync, history and trash

## Dependencies
> [!CAUTION]
> This project's license does not apply to the content of the dependencies used by `xsynapse`.

| Name + Link | Status | Last Update |
| ----------- | ------ | ----------- |
| [libutils](https://github.com/TsukiNi22/libutils) | ![](https://github.com/TsukiNi22/libutils/actions/workflows/dispatch.yml/badge.svg) | ![](https://img.shields.io/github/last-commit/TsukiNi22/libutils) |
| [libx](https://github.com/TsukiNi22/libx) | ![](https://github.com/TsukiNi22/libx/actions/workflows/ci.yml/badge.svg) | ![](https://img.shields.io/github/last-commit/TsukiNi22/libx) |

Build requirements (only needed for the [Quick Setup 1](#quick-setup---1-all)):

| Name | Version | Fedora (`dnf`) | Debian/Ubuntu (`apt`) |
| ---- | ------- | -------------- | --------------------- |
| clang | C++20 | `clang` | `clang` |
| CMake | 3.20 | `cmake` | `cmake` |
| libutils | 5.0 | `libutils` | from sources |
| libx | 0.8 | `libx` | from sources |
| SQLite (FTS5) | 3.35 | `sqlite-devel` | `libsqlite3-dev` |
| Zstandard | 1.4 | `libzstd-devel` | `libzstd-dev` |
| PCRE2 | 10 | `pcre2-devel` | `libpcre2-dev` |
| OpenSSL | 3.0 | `openssl-devel` | `libssl-dev` |
| nlohmann/json | 3 | `json-devel` | `nlohmann-json3-dev` |
| toml++ | 3 | `tomlplusplus-devel` | `libtomlplusplus-dev` |
| Python | 3 | `python3` | `python3` |
| Qt (window) | 6.5 | `libx-ui-dev` | `qt6-base-dev` |

Run time: `git` for the sync.

## Packages
> [!NOTE]
> `<name>-pre` is the pre-release of `<name>`.

| File Name | Content |
| --------- | ------- |
| `xsynapse` | program, completions, desktop entry |
| `mingw64-xsynapse` | Windows build in the MinGW sysroot |
| `xsynapse-windows-x64-setup.exe` | Windows installer |
| `xsynapse-windows-x64.zip` | Windows program and DLLs, portable |
| `xsynapse.apk` | Android application, client of your computer |

## Quick Setup - 1 (all)
> Setup into `/usr/local`

### Clone the repository
```bash
git clone https://github.com/TsukiNi22/xsynapse.git
cd xsynapse
```

### Build & install
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Optimized
sudo cmake --build build --target install --parallel $(nproc)
```

## Quick Setup - 2 (Limited)
> Setup into `/usr`

> [!WARNING]
> Fedora, Debian and Arch based distributions only, once the first release is out.

The script adds the package repository, imports its key, then installs `xsynapse`.

```bash
curl -fsSL https://raw.githubusercontent.com/TsukiNi22/xsynapse/main/setup.sh | bash -s -- --install
```

or with `wget`:
```bash
wget -qO- https://raw.githubusercontent.com/TsukiNi22/xsynapse/main/setup.sh | bash -s -- --install
```

| Argument | Effect |
| -------- | ------ |
| `--install` | install `xsynapse` after adding its repository |
| `--no-sudo` | run as root without `sudo` |

## Quick Setup - 3 (Windows)
> Setup into `Program Files`, once the first release is out

Run `xsynapse-windows-x64-setup.exe`, or unzip `xsynapse-windows-x64.zip` anywhere.

> [!WARNING]
> The setup is not signed. SmartScreen warns: `More info`, then `Run anyway`.

- The setup adds its folder to `PATH`: new terminals find `xsynapse`.
- It refuses a folder holding other files.
- An update removes the files of the former version first.
- Uninstalling keeps your vaults and settings.

| Windows limit | What happens |
| ------------- | ------------ |
| AI client installed as a script (npm) | `setup agents` prints the command to run |
| Shell completions | not provided |
| `git`, Ollama, tunnel programs | installed by you, found in `PATH` |

Cross build from Fedora:

```bash
sudo dnf install mingw64-gcc-c++ mingw64-libx json-devel tomlplusplus-devel mingw64-openssl \
    mingw64-sqlite mingw64-zstd mingw64-pcre2 mingw64-qt6-qtbase cmake python3
cmake -S . -B build-windows -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain/mingw-w64.cmake -DCMAKE_BUILD_TYPE=Optimized
cmake --build build-windows --parallel $(nproc)
```

## Usage
```bash
xsynapse vault add work ~/notes                  # a vault of notes
xsynapse import ~/obsidian --vault work          # an Obsidian vault, only read
xsynapse write '# Stop a process
== rule
signal: the exact PID'                           # prints: ok <ref>
xsynapse find signal                             # ref title > section | summary
xsynapse read <ref>                              # the section, short then detail
xsynapse setup agents                            # declare the MCP server to the AI agents
xsynapse rights grant work read                  # what the agents may do on a vault
xsynapse mcp --in work                           # MCP server bound to one vault
xsynapse setup vectors                           # search by meaning, local model
xsynapse gui                                     # the window
xsynapse tty                                     # the terminal interface
xsynapse serve                                   # the web page, this computer only
xsynapse share lan                               # for phones, with a pairing code
xsynapse sync init && xsynapse sync push         # a git repository, pushed when asked
```

Every command and option: `xsynapse --help`.

## Unit tests
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTS=ON
cmake --build build --parallel $(nproc)
ctest --test-dir build
```

Speed and answer size on a generated vault (`--help` for its options):

```bash
python3 bench/vault_bench.py --notes 2000   # the program built at the root
```

What needs a screen, a phone or an AI client: [manual tests](docs/dev/MANUAL-TESTS.md).

## Workflows/Release
### Workflows
- `ci.yml`: style, tests on Linux and Windows, packages, Android application, release, documentation
- `[windows]` in a commit message: the packages are built and tested, nothing is published

### Pre-Release (unstable)
Tag `vX.Y.Z-pre`.

### Release (stable)
Tag `vX.Y.Z`.

## License
[MIT](LICENSE), third-party code in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
