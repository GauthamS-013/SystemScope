#ifndef SYSTEMINFO_H
#define SYSTEMINFO_H

#include <string>

struct SystemInfoData{
    std::string osName;
    std::string kernelVersion;
    std::string hostName;
    std::string architecture;
    int cpuCores;
    long uptimeSec;
};

class SystemInfo{
public:
bool getSystemInfo(SystemInfoData &info);
};

#endif