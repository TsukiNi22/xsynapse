# Roadmap

Every milestone up to 1.0.0 is written. Nothing has been built, tested or released yet.

| Version | Content |
| ------- | ------- |
| 0.1.0 | format, vault, index, exact / grep / rank / fuzzy search, history |
| 0.2.0 | command line, MCP on stdio, agent setup, rights of the local agent |
| 0.3.0 | search by meaning, fusion |
| 0.4.0 | Obsidian import, export, git sync |
| 0.5.0 | window, graph in 2D and 3D |
| 0.6.0 | web, pairing, tunnels, device rights, remote MCP |
| 0.7.0 | Android |
| 1.0.0 | terminal interface, packaging, documentation |

## Before 1.0.0 is released

- First build and run of the unit tests.
- Replace the estimated token counts of the documentation by the ones `tokens_test.cpp` prints.
- The manual tests of [MANUAL-TESTS.md](MANUAL-TESTS.md).
- Check the model names, the configuration paths of the agents and the package names per system.

## After 1.0.0

- Vectors and graph layout on a worker thread in the window, the web server and the terminal interface.
- HTTP client of libx in place of the call to `curl`.
- Native support in xcluster, beside Obsidian: contract in [XCLUSTER.md](XCLUSTER.md).
