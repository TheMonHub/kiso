#ifndef RUNTIME_FOOTER_H
#define RUNTIME_FOOTER_H

#include <stdint.h>

typedef struct {
    char magic[5];
    uint64_t zip_offset;
    uint64_t zip_size;
} KisoRuntimeFooter;

#endif // RUNTIME_FOOTER_H
