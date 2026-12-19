#ifndef RAM_H
#define RAM_H

class RAM{
    private:
        unsigned long long total;
        unsigned long long free;
        unsigned long long available;
    
        public:
            RAM();
            bool readMemoryInfo();
            unsigned long long getTotal() const;
            unsigned long long getFree() const;
            unsigned long long getAvailable() const;
};

#endif