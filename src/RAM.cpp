#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include "RAM.h"

RAM::RAM()
{
    total = 0;
    free = 0;
    available = 0;
}

bool RAM::readMemoryInfo()
{
    std::ifstream file("/proc/meminfo");
    if (!file.is_open())
    {
        std::cout << "Unable to open /proc/meminfo" << std::endl;
        return false;
    }
    std::string line;
    while (std::getline(file, line))
    {
        std::istringstream data(line);
        std::string label;
        unsigned long long value;
        std::string unit;
        data >> label >> value >> unit;
        if (label == "MemTotal:")
        {
            total = value;
        }
        if (label == "MemFree:")
        {
            free = value;
        }
        if (label == "MemAvailable:")
        {
            available = value;
        }
    }
    file.close();
    return true;
}

unsigned long long RAM::getTotal() const
{
    return total;
}

unsigned long long RAM::getFree() const
{
    return free;
}

unsigned long long RAM::getAvailable() const
{
    return available;
}