#include <iostream>
#include <fstream>
#include <sstream>
#include <sys/statvfs.h>
#include <vector>
#include <string>

#include "Storage.h"

std::vector<StorageInfo> Storage::getStorageInfo()
{
    std::vector<StorageInfo> storage;
    std::ifstream mounts("/proc/mounts");

    if (!mounts.is_open())
    {
        return storage;
    }
    std::string device;
    std::string mountPoint;
    std::string filesystemType;
    std::string options;

    while (mounts >> device >> mountPoint >> filesystemType >> options)
    {
        std::string dump;
        std::string pass;

        if (!(mounts >> dump >> pass))
        {
            break;
        }

        if (filesystemType == "proc" || filesystemType == "sysfs" || filesystemType == "devtmpfs" || filesystemType == "tmpfs" || filesystemType == "cgroup" || filesystemType == "cgroup2")
        {
            continue;
        }

        struct statvfs diskInfo;

        if (statvfs(mountPoint.c_str(), &diskInfo) != 0)
        {
            continue;
        }

        double blockSize = diskInfo.f_frsize;

        double total = (diskInfo.f_blocks * blockSize) / (1024.0 * 1024.0 * 1024.0);

        double available = (diskInfo.f_bavail * blockSize) / (1024.0 * 1024.0 * 1024.0);

        double free = (diskInfo.f_bfree * blockSize) / (1024.0 * 1024.0 * 1024.0);

        double used = total - free;

        if (total <= 0.0)
        {
            continue;
        }

        StorageInfo current;

        current.fileSystem = device;
        current.mountPoint = mountPoint;
        current.totalGB = total;
        current.usedGB = used;
        current.availableGB = available;
        current.usagePercentage = (used / total) * 100.0;

        storage.push_back(current);
    }

    return storage;
}
