#!/usr/bin/env python3
"""Interactive PTY test suite for both the built library and single header."""

from __future__ import annotations

import fcntl
import os
import pty
import re
import select
import signal
import struct
import subprocess
import sys
import tempfile
import termios
import time

RESULT_RE = re.compile(
    r"\[IC_RESULT_BEGIN\]disp=([^;]+);tty=([01]);cursor=([0-9]+);input=(.*?)\[IC_RESULT_END\]",
    re.S,
)
CASE_TIMEOUT_S = 15.0


def set_winsize(fd: int, rows: int = 24, cols: int = 80) -> None:
    winsize = struct.pack("HHHH", rows, cols, 0, 0)
    fcntl.ioctl(fd, termios.TIOCSWINSZ, winsize)


def read_available(master_fd: int, timeout_s: float) -> bytes:
    chunks: list[bytes] = []
    deadline = time.monotonic() + timeout_s
    while True:
        remaining = deadline - time.monotonic()
        if remaining <= 0:
            break
        ready, _, _ = select.select([master_fd], [], [], remaining)
        if not ready:
            break
        try:
            data = os.read(master_fd, 4096)
        except OSError:
            break
        if not data:
            break
        chunks.append(data)
        # Drain immediately buffered output without waiting the full timeout.
        deadline = min(deadline, time.monotonic() + 0.03)
    return b"".join(chunks)


def run_scenario(
    driver: str,
    scenario: str,
    steps: list[tuple[bytes, float]],
    extra_args: list[str] | None = None,
) -> tuple[str, int, int, str, str]:
    master_fd, slave_fd = pty.openpty()
    set_winsize(slave_fd, 24, 80)
    env = os.environ.copy()
    env["TERM"] = "xterm-256color"
    env.pop("NO_COLOR", None)

    cmd = [driver, scenario]
    if extra_args:
        cmd.extend(extra_args)

    proc = subprocess.Popen(
        cmd,
        stdin=slave_fd,
        stdout=slave_fd,
        stderr=slave_fd,
        env=env,
        preexec_fn=os.setsid,
        close_fds=True,
    )
    os.close(slave_fd)

    output = bytearray()
    try:
        # Wait for the initial prompt to render before sending input.
        deadline = time.monotonic() + CASE_TIMEOUT_S
        while b"pty" not in output and time.monotonic() < deadline:
            chunk = read_available(master_fd, 0.1)
            if chunk:
                output.extend(chunk)
            elif proc.poll() is not None:
                break

        for payload, pause_s in steps:
            if proc.poll() is not None:
                break
            if payload:
                try:
                    os.write(master_fd, payload)
                except OSError:
                    break
            if pause_s > 0:
                output.extend(read_available(master_fd, pause_s))

        while time.monotonic() < deadline:
            chunk = read_available(master_fd, 0.1)
            if chunk:
                output.extend(chunk)
                if b"[IC_RESULT_END]" in output:
                    break
            if proc.poll() is not None:
                output.extend(read_available(master_fd, 0.1))
                break

        if proc.poll() is None:
            os.killpg(os.getpgid(proc.pid), signal.SIGKILL)
            proc.wait(timeout=5)
            raise AssertionError(
                f"{scenario}: timed out waiting for result. Output: {output.decode('utf-8', 'replace')!r}"
            )
    finally:
        os.close(master_fd)

    text = output.decode("utf-8", "replace")
    if proc.returncode != 0:
        raise AssertionError(f"{scenario}: exited with {proc.returncode}. Output: {text!r}")

    match = RESULT_RE.search(text)
    if not match:
        raise AssertionError(f"{scenario}: missing result marker. Output: {text!r}")

    disp, tty_flag, cursor, raw_value = match.groups()
    value = raw_value.replace("\\r", "\r").replace("\\n", "\n").replace("\\\\", "\\")
    return disp, int(tty_flag), int(cursor), value, text


def assert_eq(actual: object, expected: object, label: str) -> None:
    if actual != expected:
        raise AssertionError(f"{label}: expected {expected!r}, got {actual!r}")


def main(argv: list[str]) -> int:
    if len(argv) != 2:
        print(f"Usage: {argv[0]} <pty-driver>", file=sys.stderr)
        return 2
    driver = argv[1]

    # 1. Basic editing, cursor movement, and submission.
    disp, tty_flag, _, value, _ = run_scenario(
        driver,
        "basic_edit",
        [
            (b"world", 0.05),
            (b"\x01", 0.05),  # Ctrl+A: start of line
            (b"hello ", 0.05),
            (b"\r", 0.05),
        ],
    )
    assert_eq((disp, tty_flag, value), ("submit", 1, "hello world"), "basic_edit")

    # 2. Ctrl+C on empty buffer returns interrupt disposition.
    disp, tty_flag, _, value, _ = run_scenario(
        driver,
        "ctrl_c",
        [(b"\x03", 0.1)],
    )
    assert_eq((disp, tty_flag, value), ("interrupt", 1, "<CTRL+C>"), "ctrl_c")

    # 3. Ctrl+D on empty buffer returns EOF disposition.
    disp, tty_flag, _, value, _ = run_scenario(
        driver,
        "ctrl_d",
        [(b"\x04", 0.1)],
    )
    assert_eq((disp, tty_flag, value), ("eof", 1, "<CTRL+D>"), "ctrl_d")

    # 4. Tab completion expands a unique prefix cleanly.
    disp, _, _, value, _ = run_scenario(
        driver,
        "completion",
        [
            (b"alph", 0.05),
            (b"\t", 0.1),
            (b"\r", 0.05),
        ],
    )
    assert_eq((disp, value), ("submit", "alpha"), "completion")

    # 5. Multiline continuation callback keeps editing until braces balance.
    disp, _, _, value, _ = run_scenario(
        driver,
        "multiline_callback",
        [
            (b"fn {", 0.05),
            (b"\r", 0.08),
            (b"body}", 0.05),
            (b"\r", 0.05),
        ],
    )
    assert_eq((disp, value), ("submit", "fn {\nbody}"), "multiline_callback")

    # 6. Ctrl+R fuzzy history search selects matching entry from file-backed history.
    with tempfile.TemporaryDirectory(prefix="isocline-pty-hist-") as tmpdir:
        hist_file = os.path.join(tmpdir, "history.txt")
        disp, _, _, value, _ = run_scenario(
            driver,
            "history_search",
            [
                (b"\x12", 0.15),  # Ctrl+R opens history search menu
                (b"cmake", 0.15),
                (b"\t", 0.12),  # Insert selected entry into buffer
                (b"\r", 0.1),  # Submit buffer
            ],
            extra_args=[hist_file],
        )
    assert_eq((disp, value), ("submit", "cmake --build build"), "history_search")

    # 7. Abbreviation expands when followed by a space.
    disp, _, _, value, _ = run_scenario(
        driver,
        "abbreviation",
        [
            (b"gc ", 0.08),
            (b"-m ok", 0.05),
            (b"\r", 0.05),
        ],
    )
    assert_eq((disp, value), ("submit", "git commit -m ok"), "abbreviation")

    # 8. Vi mode: Escape enters normal mode, x deletes character, i resumes insert.
    disp, _, _, value, _ = run_scenario(
        driver,
        "vi_mode",
        [
            (b"abXd", 0.05),
            (b"\x1b", 0.12),  # Escape -> normal mode (cursor on 'd')
            (b"h", 0.05),  # Move left onto 'X'
            (b"x", 0.05),  # Delete 'X'
            (b"i", 0.05),  # Return to insert mode
            (b"c", 0.05),  # Insert 'c' before 'd'
            (b"\r", 0.05),
        ],
    )
    assert_eq((disp, value), ("submit", "abcd"), "vi_mode")

    # 9. Custom searchable menu via runoff keybinding.
    disp, _, _, value, _ = run_scenario(
        driver,
        "custom_menu",
        [
            (b"\x1bOR", 0.15),  # F3 -> runoff opens custom menu
            (b"two", 0.12),  # Filter to item-two
            (b"\r", 0.12),  # Accept and request submit
        ],
    )
    assert_eq((disp, value), ("submit", "item-two"), "custom_menu")

    # 10. Bracketed paste inserts literal multiline text without premature submit.
    disp, _, _, value, _ = run_scenario(
        driver,
        "bracketed_paste",
        [
            (b"\x1b[200~line1\nline2\x1b[201~", 0.15),
            (b"\r", 0.05),
        ],
    )
    assert_eq((disp, value), ("submit", "line1\nline2"), "bracketed_paste")

    # 11. Initial input with explicit cursor position inserts at offset 3.
    disp, _, _, value, _ = run_scenario(
        driver,
        "initial_cursor",
        [
            (b"XYZ", 0.08),
            (b"\r", 0.05),
        ],
    )
    assert_eq((disp, value), ("submit", "abcXYZdef"), "initial_cursor")

    print(f"All 11 interactive PTY scenarios passed for {os.path.basename(driver)}.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))
