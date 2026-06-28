# Agent Notes

- Prefer `rtk` wrappers for command output when they fit the task, especially `rtk read`, `rtk grep`, `rtk git`, `rtk diff`, `rtk pip`, and other supported subcommands.
- On Windows, avoid `rtk ls` unless a Unix-style `ls` is available on PATH. Use PowerShell `Get-ChildItem` directly when needed.
- Use `jcodemunch-mcp` for token-efficient source exploration, indexing, and MCP/codebase analysis workflows.
- Installed tools:
  - `rtk.exe` is available on PATH from the Cargo bin directory.
  - `jcodemunch-mcp.exe` is available from the Python 3.12 Scripts directory.
