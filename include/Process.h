#ifndef Process_H
#define Process_H
#include <string>
#include <vector>
#include <map>
#include <chrono>

struct ProcessInfo
{
    int pid;
    std::string pname;
    double memoryMB;
    int thread;
    std::string state;
    double cpuUsage;
};

class Process{
    private:
    std::map<int,long long>previousCPU;
    std::chrono::steady_clock::time_point lastSampleTime;

    public:
    Process();
    std::vector<ProcessInfo> getProcesses();
};

#endif