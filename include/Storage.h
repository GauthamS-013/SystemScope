#ifndef STORAGE_H
#define STORAGE_H

#include <string>
#include <vector>

struct StorageInfo
{
    std::string fileSystem;
    std::string mountPoint;

    double totalGB;
    double usedGB;
    double availableGB;
    double usagePercentage;
};

class Storage
{
public:
    std::vector<StorageInfo> getStorageInfo();
};

#endif