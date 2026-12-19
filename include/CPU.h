#ifndef CPU_H
#define CPU_H

class CPU{
    private:
        unsigned long long previousTotal;
        unsigned long long previousIdle;

    public:
        CPU();
        bool readCPUUsage(double &usage);
};

#endif