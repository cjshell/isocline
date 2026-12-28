"""Generate the C API and keycode reference pages from cjsh-isocline headers."""

from __future__ import annotations

from collections import OrderedDict
from dataclasses import dataclass, field
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[2]
HEADER = ROOT / "cjsh-isocline/src/isocline.h"
KEYBINDINGS_HEADER = ROOT / "cjsh-isocline/src/keybinding/keybindings.h"
KEYCODES_HEADER = ROOT / "cjsh-isocline/src/keybinding/keycodes.h"

GROUP_TITLES = {
    "readline": "Readline",
    "bbcode": "Formatted text (BBCode)",
    "history": "History",
    "completion": "Completion",
    "highlight": "Syntax highlighting",
    "options": "Options",
    "keybinding": "Key bindings and command palette",
    "completex": "Advanced completion",
    "helper": "Character classes and helpers",
    "term": "Terminal output",
    "async": "Async control",
    "alloc": "Memory allocation",
}


@dataclass
class ApiItem:
    name: str
    kind: str
    signature: str
    doc: str


@dataclass
class ApiGroup:
    key: str
    title: str
    summary: str = ""
    items: list[ApiItem] = field(default_factory=list)


def on_config(config):
    version = (ROOT / "VERSION").read_text(encoding="utf-8").strip()
    commit = (ROOT / "CJSH_COMMIT").read_text(encoding="utf-8").strip()
    config.extra["release"] = version
    config.extra["cjsh_commit"] = commit


def clean_doc(lines: list[str]) -> str:
    """Convert Doxygen /// lines into clean Markdown."""
    raw = [re.sub(r"^\s*///\s?", "", line).rstrip() for line in lines]
    out: list[str] = []
    in_fence = False

    for line in raw:
        stripped = line.strip()
        if stripped.startswith("```"):
            if not in_fence and stripped == "```":
                out.append("```text")
            else:
                out.append("```")
            in_fence = not in_fence
            continue
        if in_fence:
            out.append(line)
            continue

        # Replace Doxygen inline tags.
        text = re.sub(r"\\a\s+([A-Za-z0-9_]+)", r"`\1`", line)
        text = re.sub(r"\\ref\s+([A-Za-z0-9_]+)", r"`\1`", text)
        text = re.sub(
            r"^\s*@param\s+([A-Za-z0-9_]+)\s*(.*)$",
            lambda m: f"- `{m.group(1)}`: {m.group(2).strip()}",
            text,
        )
        text = re.sub(
            r"^\s*@returns?\s+(.*)$",
            lambda m: f"**Returns:** {m.group(1).strip()}",
            text,
        )
        text = re.sub(
            r"^\s*@see\s+(.*)$",
            lambda m: f"**See also:** {m.group(1).strip()}",
            text,
        )
        # Fix minor unmatched backticks in upstream comments if present.
        if text.count("`") % 2 == 1 and text.endswith("`"):
            text = text[:-1]
        out.append(text)

    if in_fence:
        out.append("```")

    return "\n".join(out).strip()


def extract_item_name(stmt: str) -> tuple[str, str] | None:
    stripped = stmt.strip()

    if stripped.startswith("#define "):
        match = re.match(r"#define\s+(IC_[A-Za-z0-9_]+)\b", stripped)
        if not match or match.group(1) == "IC_ISOCLINE_H":
            return None
        return match.group(1), "macro"

    if stripped.startswith("typedef "):
        if "(" in stripped and ")" in stripped and "{" not in stripped:
            match = re.search(r"\(\s*\*?\s*(ic_[A-Za-z0-9_]+)\s*\)", stripped)
            if match:
                return match.group(1), "callback"
        match = re.search(r"\b(ic_[A-Za-z0-9_]+)\s*;\s*$", stripped)
        if match:
            kind = "enum" if "enum " in stripped else "struct" if "struct " in stripped else "typedef"
            return match.group(1), kind
        return None

    if stripped.startswith("struct "):
        return None

    # Function prototype: ret_type ic_name(params);
    match = re.search(r"\b(ic_[A-Za-z0-9_]+)\s*\(", stripped)
    if match:
        return match.group(1), "function"
    return None


def parse_isocline_header(path: Path) -> list[ApiGroup]:
    lines = path.read_text(encoding="utf-8").splitlines()
    groups: OrderedDict[str, ApiGroup] = OrderedDict()

    def get_group(key: str, title: str | None = None) -> ApiGroup:
        if key not in groups:
            groups[key] = ApiGroup(key=key, title=GROUP_TITLES.get(key, title or key.title()))
        return groups[key]

    current_group = get_group("readline", "Readline")
    doc_lines: list[str] = []
    i = 0
    n = len(lines)

    while i < n:
        line = lines[i]
        stripped = line.strip()

        # Skip block comments /*! ... */ and /* ... */.
        if stripped.startswith("/*"):
            while i < n and "*/" not in lines[i]:
                i += 1
            i += 1
            doc_lines.clear()
            continue

        # Doxygen group header.
        group_match = re.match(r"^///\s*\\defgroup\s+([A-Za-z0-9_]+)(?:\s+(.*))?$", stripped)
        if group_match:
            key = group_match.group(1)
            title = (group_match.group(2) or "").strip()
            current_group = get_group(key, title)
            i += 1
            summary_lines: list[str] = []
            while i < n and lines[i].strip().startswith("///"):
                s = lines[i].strip()
                if s in ("/// \\{", "/// \\}"):
                    i += 1
                    break
                summary_lines.append(lines[i])
                i += 1
            summary = clean_doc(summary_lines)
            if summary and not current_group.summary:
                current_group.summary = summary
            doc_lines.clear()
            continue

        if stripped in ("/// \\{", "/// \\}"):
            doc_lines.clear()
            i += 1
            continue

        if stripped.startswith("///"):
            doc_lines.append(line)
            i += 1
            continue

        if not stripped or stripped.startswith("//") or stripped.startswith("#if") or stripped.startswith("#else") or stripped.startswith("#endif") or stripped.startswith("#include") or stripped.startswith("extern \"C\"") or stripped == "}":
            if not stripped or stripped.startswith("//"):
                pass
            else:
                doc_lines.clear()
            i += 1
            continue

        if stripped.startswith("#define "):
            stmt = line
            while stmt.rstrip().endswith("\\") and i + 1 < n:
                i += 1
                stmt += "\n" + lines[i]
            parsed = extract_item_name(stmt)
            if parsed:
                name, kind = parsed
                current_group.items.append(
                    ApiItem(name=name, kind=kind, signature=stmt.strip(), doc=clean_doc(doc_lines))
                )
            doc_lines.clear()
            i += 1
            continue

        # Multi-line declaration (struct, enum, typedef, or function prototype).
        stmt_lines = [line]
        brace_depth = line.count("{") - line.count("}")
        while i + 1 < n and (brace_depth > 0 or not stmt_lines[-1].rstrip().endswith(";")):
            i += 1
            next_line = lines[i]
            stmt_lines.append(next_line)
            brace_depth += next_line.count("{") - next_line.count("}")
        stmt = "\n".join(stmt_lines).strip()
        parsed = extract_item_name(stmt)
        if parsed:
            name, kind = parsed
            current_group.items.append(
                ApiItem(name=name, kind=kind, signature=stmt, doc=clean_doc(doc_lines))
            )
        doc_lines.clear()
        i += 1

    return list(groups.values())


def render_api_reference() -> str:
    groups = parse_isocline_header(HEADER)
    version = (ROOT / "VERSION").read_text(encoding="utf-8").strip()
    commit = (ROOT / "CJSH_COMMIT").read_text(encoding="utf-8").strip()[:12]

    total = sum(len(g.items) for g in groups)
    parts = [
        f'<p class="api-meta">Generated from <code>cjsh-isocline/src/isocline.h</code> · v{version} · cjsh <code>{commit}</code> · {total} public symbols</p>'
    ]

    for group in groups:
        if not group.items:
            continue
        parts.append(f"## {group.title} {{#{group.key}}}")
        if group.summary:
            parts.append(group.summary)
        for item in group.items:
            anchor = item.name.lower()
            parts.append(f"### `{item.name}` {{#{anchor}}}")
            parts.append(f"```c\n{item.signature}\n```")
            if item.doc:
                parts.append(item.doc)
    return "\n\n".join(parts)


def render_keycodes_reference() -> str:
    kb_text = KEYBINDINGS_HEADER.read_text(encoding="utf-8")
    kc_text = KEYCODES_HEADER.read_text(encoding="utf-8")

    actions = re.findall(r"^\s*(IC_KEY_ACTION_[A-Z0-9_]+)\b", kb_text, re.M)
    actions = [a for a in actions if a != "IC_KEY_ACTION__MAX"]

    modifiers = re.findall(r"^#define\s+(IC_KEY_(?:MOD|WITH|NO_MODS|MODS)[A-Z0-9_]*)(?:\(([^)]*)\))?\s+(.+)$", kc_text, re.M)
    control_keys = re.findall(r"^#define\s+(IC_KEY_(?:NONE|CTRL_[A-Z]|BELL|BACKSP|TAB|LINEFEED|ENTER|ESC|SPACE|CTRL_SPACE|RUBOUT|UNICODE_MAX))\s+(.+)$", kc_text, re.M)
    virtual_keys = re.findall(r"^#define\s+(IC_KEY_(?:VIRT|UP|DOWN|LEFT|RIGHT|HOME|END|DEL|PAGEUP|PAGEDOWN|INS|F[0-9]+|F|CTRL_[A-Z]+|SHIFT_TAB))(?:\(([^)]*)\))?\s+(.+)$", kc_text, re.M)
    events = re.findall(r"^#define\s+(IC_KEY_(?:EVENT_[A-Z0-9_]+|PASTE_[A-Z0-9_]+))\s+(.+)$", kc_text, re.M)

    parts = [
        "Include `<isocline.h>` to receive all declarations from `keybinding/keybindings.h` and `keybinding/keycodes.h`.",
        "## Key actions {#key-actions}",
        "Pass these `ic_key_action_t` identifiers to `ic_bind_key()`, `ic_get_key_binding()`, and `ic_execute_key_action()`.",
        "| Action | Name string |\n| --- | --- |\n"
        + "\n".join(f"| `{a}` | `{a.removeprefix('IC_KEY_ACTION_').lower()}` |" for a in actions),
        "## Key binding structs {#key-binding-structs}",
        """```c
typedef struct ic_key_binding_entry_s {
    ic_keycode_t key;
    ic_key_action_t action;
} ic_key_binding_entry_t;

typedef struct ic_key_binding_profile_info_s {
    const char* name;
    const char* description;
} ic_key_binding_profile_info_t;
```""",
        "## Modifier masks and helpers {#modifiers}",
        "| Macro | Definition |\n| --- | --- |\n"
        + "\n".join(
            f"| `{name}({params})`" if params else f"| `{name}`"
            + f" | `{defn.strip()}` |"
            for name, params, defn in modifiers
        ),
        "## Control and ASCII keys {#control-keys}",
        "| Constant | Value |\n| --- | --- |\n"
        + "\n".join(f"| `{name}` | `{defn.strip()}` |" for name, defn in control_keys),
        "## Virtual and modified keys {#virtual-keys}",
        "| Constant | Definition |\n| --- | --- |\n"
        + "\n".join(
            (f"| `{name}({params})`" if params else f"| `{name}`")
            + f" | `{defn.strip()}` |"
            for name, params, defn in virtual_keys
        ),
        "## Internal and terminal event codes {#events}",
        "| Event code | Definition |\n| --- | --- |\n"
        + "\n".join(f"| `{name}` | `{defn.strip()}` |" for name, defn in events),
        "## Inline key constructors {#constructors}",
        """```c
static inline ic_keycode_t ic_key_char(char c);
static inline ic_keycode_t ic_key_unicode(uint32_t u);
```""",
    ]
    return "\n\n".join(parts)


def on_page_markdown(markdown, page, **kwargs):
    if page.file.src_uri == "reference/api.md":
        return markdown.replace("<!-- API_REFERENCE -->", render_api_reference())
    if page.file.src_uri == "reference/keycodes.md":
        return markdown.replace("<!-- KEYCODES_REFERENCE -->", render_keycodes_reference())
    return markdown
