#ifndef PIXCOPYPROC_H
#define PIXCOPYPROC_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t source_width;
    uint32_t source_height;
    uint32_t destination_width;
    uint32_t destination_height;
    uint32_t rotation_degrees;
    uint32_t interval_ms;
} pixcopy_config_t;

int pixcopy_validate_config(const pixcopy_config_t *config, char *error,
                            size_t error_size);
int pixcopy_copy_frame(const pixcopy_config_t *config,
                       const uint8_t *source, uint8_t *destination,
                       size_t source_size, size_t destination_size,
                       char *error, size_t error_size);

#endif
