# Third-party notices

xsynapse is under the [MIT license](LICENSE). It uses:

| Project | Used for | License | How |
| ------- | -------- | ------- | --- |
| [libutils](https://github.com/TsukiNi22/libutils) | errors, attributes | MIT | static link |
| [libx](https://github.com/TsukiNi22/libx) | shared parts of the xsuite applications | MIT | static link |
| [SQLite](https://sqlite.org) | index, full text search (FTS5) | Public domain | dynamic link |
| [Zstandard](https://github.com/facebook/zstd) | packed history and large notes | BSD-3-Clause | dynamic link |
| [PCRE2](https://github.com/PCRE2Project/pcre2) | regular expression search | BSD-3-Clause with exception | dynamic link |
| [Qt 6](https://www.qt.io) | window | LGPL-3.0 | dynamic link |
| [OpenSSL](https://openssl.org) | keys, pairing, TLS | Apache-2.0 | dynamic link |
| [JSON for Modern C++](https://github.com/nlohmann/json) | messages, through libx | MIT | headers |
| [toml++](https://github.com/marzer/tomlplusplus) | settings, through libx | MIT | headers |
| [GCC runtime](https://gcc.gnu.org), [winpthreads](https://www.mingw-w64.org) | Windows only | GPL-3.0 with runtime exception, MIT | dynamic link |

The Windows zip and setup ship these DLLs and their dependencies.
Their `licenses/` folder holds the texts; `packages.txt` lists each DLL.

[git](https://git-scm.com) (GPL-2.0) and [curl](https://curl.se) are run as programs of the system, never linked.
An embedding model is served by a server the user installs (Ollama or any server of the same API): no model is shipped.
