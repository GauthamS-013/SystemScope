#include <iostream>
#include <fstream>
#include <sstream>
#include "CPU.h"
#include <string>

CPU::CPU()
{
    previousTotal = 0;
    previousIdle = 0;
}

bool CPU::readCPUUsage(double &usage)
{
    std::ifstream file("/proc/stat");
    if (!file.is_open())
    {
        std::cout << "Unable to open /proc/stat" << std::endl;
        return false;
    }

    std::string line;
    std::getline(file, line);
    std::istringstream data(line);

    std::string cpuLabel;
    unsigned long long user, nice, system, idle;
    unsigned long long iowait, irq, softirq, steal;

    data >> cpuLabel >> user >> nice >> system >> idle >> iowait >> irq >> softirq >> steal;

    unsigned long long totalTime = user + nice + system + idle + iowait + irq + softirq + steal;
    unsigned long long idleTime = idle + iowait;

    if(previousTotal ==0){
        previousTotal = totalTime;
        previousIdle = idleTime;

        return false;
    }

    unsigned long long totalDifference = totalTime - previousTotal;
    unsigned long long idleDifference = idleTime - previousIdle;
    if(totalDifference == 0){
        return false;
    }

    usage = (double)(totalDifference-idleDifference)/totalDifference*100.0;

    previousTotal = totalTime;
    previousIdle = idleTime;
    
    return true;
}
