<!-- SPDX-License-Identifier: MIT -->

# ctimeout

`ctimeout` runs a command with a time limit. It sends signals only to its direct child process.

## Build

Tested on Debian GNU/Linux 12 (bookworm) with GCC 12.2. The build requires CMake 3.25 or later. Signal name lookup requires glibc 2.32 or later.

```sh
cmake -S . -B build
cmake --build build
```

## Usage

```text
ctimeout [-s SIG] SECONDS COMMAND [ARG...]
```

Specify the time limit as a positive whole number of seconds. Use `-s` to choose a signal by number or name, such as `15`, `TERM`, or `SIGTERM`. Use a number for real-time signals.

```sh
./build/ctimeout --help
./build/ctimeout 3 echo "two words"
./build/ctimeout -s SIGINT 1 sleep 5
```

When the time limit expires, `ctimeout` sends the selected signal (default `SIGTERM`). If the command is still running one second later, `ctimeout` sends `SIGKILL`. Selecting `SIGKILL` sends it as soon as the time limit expires.

## Exit status

If the command exits normally before the timeout, `ctimeout` returns the command's exit status.

| Status | Meaning |
| --- | --- |
| 124 | The time limit expired, even if the command handled the signal and exited successfully. |
| 127 | The command or its interpreter could not be found. |
| 126 | The command could not be started for another reason. |
| 1 | Invalid arguments, an internal error, or termination of the command by a signal before the timeout. |

## AI assistance

I used ChatGPT to help implement signal handling. I also used it to plan the work and review the code.

Examples of the kinds of questions I asked include:

- What do I need to know to implement the `-s` option?
- How does `waitpid()` work with `WNOHANG`? Can you show an example?
- Can you review the code and suggest improvements?

## License

[MIT License](LICENSE).
