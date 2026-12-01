#ifndef COMMON_H
#define COMMON_H

#include <stdint.h>
#include <sys/uio.h>

struct patch
{
    uint64_t offset;
    const char data[0x100];
    int size;
};

#endif // COMMON_H
