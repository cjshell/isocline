# Terminal and async

Isocline exposes low-level ANSI terminal primitives, shell-integration markers, terminal handoff functions, and thread-safe or signal-safe wakeup hooks.

## Low-level terminal output

Bracket direct terminal writes between [`ic_term_init()`](../reference/api.md#ic_term_init) and [`ic_term_done()`](../reference/api.md#ic_term_done).

```c
ic_term_init();
ic_term_color_rgb(true, 0x314fffU);
ic_term_bold(true);
ic_term_writeln("Direct terminal write");
ic_term_reset();
ic_term_flush();
ic_term_done();
```

Query detected terminal palette support with [`ic_term_get_color_bits()`](../reference/api.md#ic_term_get_color_bits) (1, 3, 4, 8, or 24 bits).

## Terminal handoff for child processes

- When launching an interactive subprocess from inside a runoff or palette callback, call [`ic_suspend_readline_terminal()`](../reference/api.md#ic_suspend_readline_terminal) before spawning the child and [`ic_resume_readline_terminal()`](../reference/api.md#ic_resume_readline_terminal) after it exits.
- When running commands between readline calls in a shell or REPL, call [`ic_prepare_terminal_for_command()`](../reference/api.md#ic_prepare_terminal_for_command) before execution and [`ic_recover_terminal()`](../reference/api.md#ic_recover_terminal) after reclaiming the terminal.
- Enable OSC 133 semantic prompt/output markers with [`ic_enable_terminal_region_marking()`](../reference/api.md#ic_enable_terminal_region_marking), then bracket command execution with [`ic_mark_command_start()`](../reference/api.md#ic_mark_command_start) and [`ic_mark_command_finished()`](../reference/api.md#ic_mark_command_finished).

## Signal safety and thread safety

Follow these concurrency rules when integrating signals or background threads:

| Function | Safe from POSIX signal handler? | Safe from another thread? | Notes |
| --- | --- | --- | --- |
| [`ic_notify_resize()`](../reference/api.md#ic_notify_resize) | Yes | Yes | Wakes the input loop after `SIGWINCH` |
| [`ic_notify_readline()`](../reference/api.md#ic_notify_readline) | Yes | Yes | Preserves `errno` and runs the event callback on the readline thread |
| [`ic_push_key_event()`](../reference/api.md#ic_push_key_event) | No (takes a lock) | Yes (after init) | Injects a key event before the next read |
| [`ic_async_stop()`](../reference/api.md#ic_async_stop) | No | Yes | Interrupts the active readline loop |
| [`ic_queue_notification()`](../reference/api.md#ic_queue_notification) | No | No (readline thread only) | Displays plain text above the active prompt at the next safe boundary |

### Event callbacks and periodic prompt refreshes

- Register an event callback with [`ic_set_readline_event_callback()`](../reference/api.md#ic_set_readline_event_callback). Trigger it safely from signals or worker threads via [`ic_notify_readline()`](../reference/api.md#ic_notify_readline).
- Schedule periodic prompt updates (such as a live clock or background status) with [`ic_set_prompt_refresh()`](../reference/api.md#ic_set_prompt_refresh). Inside the callback, call [`ic_current_loop_reset()`](../reference/api.md#ic_current_loop_reset) or [`ic_current_loop_refresh_status()`](../reference/api.md#ic_current_loop_refresh_status).
- Use [`ic_set_idle_timeout()`](../reference/api.md#ic_set_idle_timeout) to pause readline with `IC_READLINE_DISPOSITION_IDLE` after inactivity.
