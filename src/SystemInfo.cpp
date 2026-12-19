#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <sys/utsname.h>
#include <unistd.h>
#include "SystemInfo.h"

bool SystemInfo::getSystemInfo(SystemInfoData &info){
    struct utsname systemData;
    if(uname(&systemData)!=0){
        return false;
    }

    info.kernelVersion = systemData.release;
    info.hostName = systemData.nodename;
    info.architecture = systemData.machine;

    info.cpuCores = sysconf(_SC_NPROCESSORS_ONLN);

    std::ifstream osFile("/etc/os-release");

    if(osFile.is_open()){
        std::string line;
        while(std::getline(osFile,line)){
            if(line.find("PRETTY_NAME=")==0){
                info.osName = line.substr(12);

                if(info.osName.size()>=2 && info.osName.front()=='"' && info.osName.back()=='"'){
                    info.osName = info.osName.substr(1,info.osName.size()-2);
                }
                break;
            }
        }
    }

    std::ifstream uptimeFile("/proc/uptime");

    if(!uptimeFile.is_open()){
        return false;
    }
    double uptime=0.0;
    uptimeFile>>uptime;

    info.uptimeSec=static_cast<long>(uptime);

    return true;
}