# SystemScope

A lightweight Linux system monitor for the terminal, written in C++17. It shows system information, CPU, memory, disk usage and the top processes on a single screen, and refreshes every second.

![SystemScope screenshot](<img width="1542" height="922" alt="Screenshot 2026-12-19 133305" src="https://github.com/user-attachments/assets/c8541cb1-cde7-4436-a8cf-05c1d24d3f93" />
)

## Features

- System info: hostname, OS, kernel version, architecture, CPU cores and uptime
- Live CPU and RAM usage with colored bars
- Disk usage per mount point
- Process table showing PID, name, memory, CPU %, thread count and state
- Sort processes by memory or CPU with a single key press
- Bars change color by usage: green (normal), yellow (high), red (critical)
- Fits the terminal height, so everything is visible at once

## Requirements

- Linux (data is read from `/proc`)
- A C++17 compiler such as `g++`
- A terminal that supports ANSI colors and Unicode

## Build

```
g++ -std=c++17 main.cpp RAM.cpp CPU.cpp Process.cpp SystemInfo.cpp Storage.cpp -o systemscope
```

## Run

```
./systemscope
```

## Controls

| Key | Action |
|-----|--------|
| `M` | Sort processes by memory |
| `C` | Sort processes by CPU usage |
| `Q` | Quit |
| `Ctrl+C` | Quit |

## Warning thresholds

| Resource | Yellow | Red |
|----------|--------|-----|
| CPU | 70% | 90% |
| RAM | 75% | 90% |
| Storage | 80% | 95% |

## Project structure

| File | Purpose |
|------|---------|
| `main.cpp` | Screen layout, keyboard input and the main loop |
| `RAM.cpp` / `RAM.h` | Reads memory info from `/proc/meminfo` |
| `CPU.cpp` / `CPU.h` | Calculates CPU usage from `/proc/stat` |
| `Process.cpp` / `Process.h` | Reads per-process data from `/proc/<pid>` |
| `SystemInfo.cpp` / `SystemInfo.h` | OS, hostname, kernel, architecture and uptime |
| `Storage.cpp` / `Storage.h` | Disk usage per mount point |

## How it works

Linux exposes live system data as text files under `/proc`. SystemScope reads those files once per second and calculates usage from the change between two readings. The whole screen is built as a single string and printed in one go, which avoids flicker.

## Notes

- Per-process CPU % is relative to one core, so a process using three cores can show about 300%, the same as `top`.
- The first CPU reading shows "calculating..." because usage needs two samples.

## Possible improvements

- Per-core CPU bars
- Kill a process from the interface
- Filter or search processes by name

## Author

Gautham S
