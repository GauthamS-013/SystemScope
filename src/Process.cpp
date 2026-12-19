#include <iostream>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <algorithm>
#include <cctype>
#include <vector>
#include <map>
#include <unistd.h>
#include "Process.h"

bool readProcessCPUTime(int pid, long long &cpuTime)
{
    std::string path = "/proc/" + std::to_string(pid) + "/stat";
    std::ifstream file(path);
    if (!file.is_open())
    {
        return false;
    }

    std::string line;
    if (!std::getline(file, line))
    {
        return false;
    }

    size_t position = line.find_last_of(')');
    if (position == std::string::npos)
    {
        return false;
    }

    std::string remaining = line.substr(position + 2);

    std::istringstream data(remaining);

    std::string state;
    long long utime, stime; // user time,kernal time

    if (!(data >> state))
    {
        return false;
    }

    long long value;
    for (int i = 0; i < 10; i++)
    {
        if (!(data >> value))
        {
            return false;
        }
    }
    if (!(data >> utime >> stime))
    {
        return false;
    }
    cpuTime = utime + stime;

    return true;
}

Process::Process()
{
    lastSampleTime = std::chrono::steady_clock::now();
}

std::vector<ProcessInfo> Process::getProcesses()
{
    std::vector<ProcessInfo> process;

    auto currentSampleTime = std::chrono::steady_clock::now();

    double elapsedTime = std::chrono::duration<double>(currentSampleTime - lastSampleTime).count();
    long ticksPerSecond = sysconf(_SC_CLK_TCK);

    std::filesystem::path folder = "/proc";

    for (const auto &entry : std::filesystem::directory_iterator(folder))
    {
        if (!entry.is_directory())
        {
            continue;
        }
        std::string filename = entry.path().filename().string();
        if (filename.empty() || !std::all_of(filename.begin(), filename.end(), [](unsigned char c)
                                             { return std::isdigit(c); }))
        {
            continue;
        }
        int pid = std::stoi(filename);

        long long currentCPU = 0;
        double cpuUsage = 0.0;

        if (readProcessCPUTime(pid, currentCPU))
        {
            auto previous = previousCPU.find(pid);
            if (previous != previousCPU.end() && currentCPU >= previous->second && elapsedTime > 0.0 && ticksPerSecond > 0)
            {
                long long cpuDiff = currentCPU - previous->second;
                cpuUsage = (cpuDiff / (static_cast<double>(ticksPerSecond) * elapsedTime)) * 100.0;
            }
            previousCPU[pid] = currentCPU;
        }

        std::filesystem::path status_path = entry.path() / "status";
        std::ifstream file(status_path);
        if (!file.is_open())
        {
            continue;
        }
        std::string line;
        std::string field;
        std::string pname = "";
        int processPid = 0;
        double vmrss = 0.0;
        double vmrss_mb = 0.0;
        int thread = 0;
        std::string state = "";

        while (std::getline(file, line))
        {
            std::istringstream data(line);
            data >> field;
            if (field == "Name:")
            {
                data >> pname;
            }
            else if (field == "Pid:")
            {
                data >> processPid;
            }
            else if (field == "VmRSS:")
            {
                data >> vmrss;
                vmrss_mb = vmrss / 1024.0;
            }
            else if (field == "Threads:")
            {
                data >> thread;
            }
            else if (field == "State:")
            {
                data >> state;
            }
        }

        ProcessInfo currentProcess;
        currentProcess.pid = processPid;
        currentProcess.pname = pname;
        currentProcess.memoryMB = vmrss_mb;
        currentProcess.thread = thread;
        currentProcess.state = state;
        currentProcess.cpuUsage = cpuUsage;
        process.push_back(currentProcess);
    }
    lastSampleTime = currentSampleTime;

    std::sort(process.begin(), process.end(), [](const ProcessInfo &a, const ProcessInfo &b)
              { return a.memoryMB > b.memoryMB; });

    return process;
}