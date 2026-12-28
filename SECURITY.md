# Security Policy

## Reporting a vulnerability

Report suspected vulnerabilities privately through [cjsh's private advisory form](https://github.com/cjshell/cjsh/security/advisories/new) for editor C code bugs. For standalone packaging or build issues, use this repository's **Security -> Report a vulnerability** page.
Do not post exploit payloads, sensitive logs, or credentials in public issues or pull requests.

Include where available:

- Affected release tag or `CJSH_COMMIT` hash, operating system, compiler, and integration method (single header, static library, or shared library).
- A minimal reproducer, expected behavior, actual behavior, and impact.
- Relevant sanitizer logs (`ISOCLINE_ENABLE_ASAN=ON`, `ISOCLINE_ENABLE_UBSAN=ON`).

## Supported versions

Security fixes target the latest stable release and the development branch of `cjshell/cjsh`.
When a fix ships in a stable `cjsh` release, the matching `cjshell/isocline` tag publishes updated library sources and `isocline.h`.

## Security boundaries

Isocline is an in-process terminal line editor library, not a sandbox.

- **Untrusted BBCode text.** Escape untrusted strings with `ic_escape_bbcode()` before passing them to `ic_print()`, `ic_println()`, `ic_printf()`, or `ic_vprintf()`.
- **History files.** History files can contain secrets entered by users. Protect file permissions and avoid logging credentials to persistent history.
- **Host callbacks.** Completers, highlighters, runoff handlers, and command palette handlers execute with the host process permissions.
- **Memory safety.** Out-of-bounds reads or writes, use-after-free bugs, integer overflows, or terminal escape parsing crashes on hostile input are valid security reports.
