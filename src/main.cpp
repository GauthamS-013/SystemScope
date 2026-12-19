#include <iostream>
#include <thread>
#include <chrono>
#include <iomanip>
#include <vector>
#include <algorithm>
#include <string>
#include <sstream>
#include <termios.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <csignal>

#include "RAM.h"
#include "CPU.h"
#include "Process.h"
#include "SystemInfo.h"
#include "Storage.h"

// Colored usage bar: green normally, yellow at warn, red at crit.
// Replaces the old displayUsageBar() and displayWarnings().
std::string colorBar(double usage, double warn, double crit, int width = 20)
{
    usage = std::clamp(usage, 0.0, 100.0);
    int filled = static_cast<int>(usage / 100.0 * width);

    const char *color = usage >= crit   ? "\033[31m"
                        : usage >= warn ? "\033[33m"
                                        : "\033[32m";

    std::string s = std::string("[") + color;
    for (int i = 0; i < width; i++)
    {
        s += (i < filled) ? "█" : "░";
    }
    s += "\033[0m]";
    return s;
}

int terminalHeight()
{
    struct winsize w;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == 0 && w.ws_row > 0)
    {
        return w.ws_row;
    }
    return 24;
}

// Builds one complete frame as a string so it can be written in a single call.
std::string buildFrame(const SystemInfoData &info, bool haveInfo,
                       double ramPct, double usedMem, double totalMem,
                       bool cpuReady, double cpuUsage,
                       const std::vector<StorageInfo> &disks,
                       const std::vector<ProcessInfo> &procs,
                       const std::string &sortMode)
{
    std::ostringstream out;
    out << std::fixed << std::setprecision(1);
    const std::string line(74, '-');

    // Header
    out << "\033[1mSystemScope\033[0m";
    if (haveInfo)
    {
        long d = info.uptimeSec / 86400;
        long h = (info.uptimeSec % 86400) / 3600;
        long m = (info.uptimeSec % 3600) / 60;
        out << "  " << info.hostName << " | " << info.osName << " | "
            << info.kernelVersion << " | " << info.architecture << " | "
            << info.cpuCores << " cores | up " << d << "d " << h << "h " << m << "m";
    }
    out << "\033[K\n"
        << line << "\033[K\n";

    // CPU
    out << std::left << std::setw(6) << "CPU";
    if (cpuReady)
    {
        out << colorBar(cpuUsage, 70, 90) << " " << std::right << std::setw(5) << cpuUsage << "%";
    }
    else
    {
        out << "calculating...";
    }
    out << "\033[K\n";

    // RAM
    out << std::left << std::setw(6) << "RAM"
        << colorBar(ramPct, 75, 90) << " " << std::right << std::setw(5) << ramPct << "%   "
        << std::setprecision(2) << usedMem << " / " << totalMem << " GB"
        << std::setprecision(1) << "\033[K\n";

    // Disks (limited to 3 so many mounts can't push everything off screen)
    int diskCount = 0;
    for (const auto &disk : disks)
    {
        if (diskCount++ >= 3)
        {
            break;
        }
        out << std::left << std::setw(6) << disk.mountPoint.substr(0, 5)
            << colorBar(disk.usagePercentage, 80, 95) << " " << std::right << std::setw(5)
            << disk.usagePercentage << "%   "
            << disk.usedGB << " / " << disk.totalGB << " GB\033[K\n";
    }

    out << line << "\033[K\n";

    // Process table header
    out << std::left << std::setw(8) << "PID" << std::setw(22) << "NAME"
        << std::right << std::setw(10) << "MEM(MB)" << std::setw(8) << "CPU%"
        << std::setw(6) << "THR" << "  S\033[K\n";

    // header(2) + cpu/ram(2) + disks + separator + table head + separator + footer
    int fixedLines = 2 + 2 + std::min<int>(disks.size(), 3) + 1 + 1 + 1 + 1;
    int rows = std::max(1, terminalHeight() - fixedLines - 1);

    int shown = 0;
    for (const auto &p : procs)
    {
        if (shown++ >= rows)
        {
            break;
        }
        out << std::left << std::setw(8) << p.pid << std::setw(22) << p.pname.substr(0, 20)
            << std::right << std::setw(10) << p.memoryMB << std::setw(8) << p.cpuUsage
            << std::setw(6) << p.thread << "  " << p.state << "\033[K\n";
    }

    out << line << "\033[K\n";
    out << "[M] Memory  [C] CPU  [Q] Quit   sort: " << sortMode << "\033[K";
    return out.str();
}

volatile std::sig_atomic_t running = 1;

void handleSignal(int signal)
{
    running = 0;
}

class KeyboardInput
{
private:
    struct termios originalSettings;
    bool enabled = false;

public:
    KeyboardInput()
    {
        if (!isatty(STDIN_FILENO))
        {
            return;
        }

        if (tcgetattr(STDIN_FILENO, &originalSettings) == -1)
        {
            return;
        }

        struct termios newSettings = originalSettings;

        // Disable line buffering and keyboard echo
        newSettings.c_lflag &= ~(ICANON | ECHO);

        // Return immediately when no key is available
        newSettings.c_cc[VMIN] = 0;
        newSettings.c_cc[VTIME] = 0;

        if (tcsetattr(STDIN_FILENO, TCSANOW, &newSettings) == 0)
        {
            enabled = true;
        }
    }

    char getKey()
    {
        if (!enabled)
        {
            return '\0';
        }

        char key;

        if (read(STDIN_FILENO, &key, 1) == 1)
        {
            return key;
        }

        return '\0';
    }

    ~KeyboardInput()
    {
        if (enabled)
        {
            tcsetattr(STDIN_FILENO, TCSANOW, &originalSettings);
        }
    }
};

int main()
{
    RAM systemRAM;
    CPU systemCPU;
    Process systemProcess;
    SystemInfo systemInfo;
    Storage systemStorage;
    KeyboardInput keyboard;

    std::string sortMode = "MEMORY";
    std::signal(SIGINT, handleSignal);
    std::signal(SIGTERM, handleSignal);

    // Cached data, refreshed once per second
    SystemInfoData info;
    bool haveInfo = false;
    double cpuUsage = 0.0;
    bool cpuReady = false;
    double ramPct = 0.0, usedMem = 0.0, totalMem = 0.0;
    std::vector<StorageInfo> disks;
    std::vector<ProcessInfo> procs;

    systemCPU.readCPUUsage(cpuUsage); // prime the first sample

    std::cout << "\033[?25l\033[2J" << std::flush; // hide cursor, clear once

    auto nextRefresh = std::chrono::steady_clock::now();
    bool redraw = true;

    while (running)
    {
        char key = keyboard.getKey();
        if (key == 'm' || key == 'M')
        {
            sortMode = "MEMORY";
            redraw = true;
        }
        else if (key == 'c' || key == 'C')
        {
            sortMode = "CPU";
            redraw = true;
        }
        else if (key == 'q' || key == 'Q')
        {
            break;
        }

        auto now = std::chrono::steady_clock::now();
        if (now >= nextRefresh)
        {
            nextRefresh = now + std::chrono::seconds(1);

            haveInfo = systemInfo.getSystemInfo(info);

            if (systemRAM.readMemoryInfo())
            {
                totalMem = systemRAM.getTotal() / 1024.0 / 1024.0;
                double availableMem = systemRAM.getAvailable() / 1024.0 / 1024.0;
                usedMem = totalMem - availableMem;
                ramPct = (usedMem / totalMem) * 100.0;
            }

            if (systemCPU.readCPUUsage(cpuUsage))
            {
                cpuReady = true;
            }

            disks = systemStorage.getStorageInfo();
            procs = systemProcess.getProcesses();
            redraw = true;
        }

        if (redraw)
        {
            if (sortMode == "CPU")
            {
                std::sort(procs.begin(), procs.end(),
                          [](const ProcessInfo &a, const ProcessInfo &b)
                          { return a.cpuUsage > b.cpuUsage; });
            }
            else
            {
                std::sort(procs.begin(), procs.end(),
                          [](const ProcessInfo &a, const ProcessInfo &b)
                          { return a.memoryMB > b.memoryMB; });
            }

            std::cout << "\033[H"
                      << buildFrame(info, haveInfo, ramPct, usedMem, totalMem,
                                    cpuReady, cpuUsage, disks, procs, sortMode)
                      << "\033[J" << std::flush;
            redraw = false;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }

    std::cout << "\033[?25h\n" << std::flush; // show cursor again
    return 0;
}