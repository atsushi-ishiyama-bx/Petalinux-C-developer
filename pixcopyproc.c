#define _FILE_OFFSET_BITS 64
#define _POSIX_C_SOURCE 200809L

#include "pixcopyproc.h"

#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <limits.h>
#include <signal.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define PIXEL_BYTES 4U
#define CONFIG_PATH "/usr/bin/PixCopyProc.ini"
#define PHYSICAL_MEMORY_PATH "/dev/mem"

static volatile sig_atomic_t stop_requested;

static void set_error(char *error, size_t error_size, const char *format, ...)
{
    va_list arguments;

    if (error == NULL || error_size == 0U) {
        return;
    }
    va_start(arguments, format);
    (void)vsnprintf(error, error_size, format, arguments);
    va_end(arguments);
}

static bool multiply_size(size_t left, size_t right, size_t *result)
{
    if (left != 0U && right > SIZE_MAX / left) {
        return false;
    }
    *result = left * right;
    return true;
}

static bool aspect_matches(const pixcopy_config_t *config)
{
    uint64_t source_width = config->source_width;
    uint64_t source_height = config->source_height;
    uint64_t destination_width = config->destination_width;
    uint64_t destination_height = config->destination_height;

    if (config->rotation_degrees == 90U ||
        config->rotation_degrees == 270U) {
        return destination_width * source_width ==
               destination_height * source_height;
    }
    return destination_width * source_width == destination_height * source_height;
}

int pixcopy_validate_config(const pixcopy_config_t *config, char *error,
                            size_t error_size)
{
    if (config == NULL) {
        set_error(error, error_size, "configuration is missing");
        return -1;
    }
    if (config->source_width == 0U || config->source_height == 0U ||
        config->destination_width == 0U || config->destination_height == 0U) {
        set_error(error, error_size, "image dimensions must be positive");
        return -1;
    }
    if (config->rotation_degrees % 90U != 0U ||
        config->rotation_degrees > 270U) {
        set_error(error, error_size, "rotation must be 0, 90, 180, or 270");
        return -1;
    }
    if (config->interval_ms == 0U) {
        set_error(error, error_size, "interval_ms must be positive");
        return -1;
    }
    if (!aspect_matches(config)) {
        set_error(error, error_size, "source and destination aspect ratios differ");
        return -1;
    }
    return 0;
}

int pixcopy_copy_frame(const pixcopy_config_t *config,
                       const uint8_t *source, uint8_t *destination,
                       size_t source_size, size_t destination_size,
                       char *error, size_t error_size)
{
    size_t source_required;
    size_t destination_required;
    uint32_t rotated_width;
    uint32_t rotated_height;
    const uint32_t *source_pixels;
    uint32_t *destination_pixels;

    if (pixcopy_validate_config(config, error, error_size) != 0 ||
        source == NULL || destination == NULL) {
        if (source == NULL || destination == NULL) {
            set_error(error, error_size, "frame memory is missing");
        }
        return -1;
    }
    if (!multiply_size((size_t)config->source_width,
                       (size_t)config->source_height, &source_required) ||
        !multiply_size(source_required, PIXEL_BYTES, &source_required) ||
        !multiply_size((size_t)config->destination_width,
                       (size_t)config->destination_height,
                       &destination_required) ||
        !multiply_size(destination_required, PIXEL_BYTES,
                       &destination_required)) {
        set_error(error, error_size, "frame size overflows size_t");
        return -1;
    }
    if (source_size < source_required || destination_size < destination_required) {
        set_error(error, error_size, "mapped memory is smaller than the frame");
        return -1;
    }
    source_pixels = (const uint32_t *)source;
    destination_pixels = (uint32_t *)destination;

    if (config->rotation_degrees == 90U || config->rotation_degrees == 270U) {
        rotated_width = config->source_height;
        rotated_height = config->source_width;
    } else {
        rotated_width = config->source_width;
        rotated_height = config->source_height;
    }

    for (uint32_t y = 0U; y < config->destination_height; ++y) {
        uint32_t rotated_y = (uint32_t)(((uint64_t)y * rotated_height) /
                                        config->destination_height);
        for (uint32_t x = 0U; x < config->destination_width; ++x) {
            uint32_t rotated_x = (uint32_t)(((uint64_t)x * rotated_width) /
                                            config->destination_width);
            uint32_t source_x;
            uint32_t source_y;
            size_t source_index;
            size_t destination_index;

            switch (config->rotation_degrees) {
            case 0U:
                source_x = rotated_x;
                source_y = rotated_y;
                break;
            case 90U:
                source_x = rotated_y;
                source_y = config->source_height - 1U - rotated_x;
                break;
            case 180U:
                source_x = config->source_width - 1U - rotated_x;
                source_y = config->source_height - 1U - rotated_y;
                break;
            default:
                source_x = config->source_width - 1U - rotated_y;
                source_y = rotated_x;
                break;
            }
            source_index = (size_t)source_y * config->source_width + source_x;
            destination_index =
                (size_t)y * config->destination_width + x;
            destination_pixels[destination_index] = source_pixels[source_index];
        }
    }
    return 0;
}

static void handle_signal(int signal_number)
{
    (void)signal_number;
    stop_requested = 1;
}

static char *trim(char *text)
{
    char *end;

    while (*text == ' ' || *text == '\t' || *text == '\r' || *text == '\n') {
        ++text;
    }
    end = text + strlen(text);
    while (end > text &&
           (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\r' ||
            end[-1] == '\n')) {
        --end;
        *end = '\0';
    }
    return text;
}

static int parse_decimal(const char *text, uint32_t *value)
{
    uint64_t parsed = 0U;

    if (*text == '\0') {
        return -1;
    }
    for (const unsigned char *character = (const unsigned char *)text;
         *character != '\0'; ++character) {
        if (*character < '0' || *character > '9' ||
            parsed > (UINT32_MAX - (uint32_t)(*character - '0')) / 10U) {
            return -1;
        }
        parsed = parsed * 10U + (uint32_t)(*character - '0');
    }
    *value = (uint32_t)parsed;
    return 0;
}

static int parse_hex_address(const char *text, uint64_t *value)
{
    uint64_t parsed = 0U;

    if (text == NULL || value == NULL || text[0] != '0' ||
        (text[1] != 'x' && text[1] != 'X') || text[2] == '\0') {
        return -1;
    }
    for (const unsigned char *character = (const unsigned char *)text + 2;
         *character != '\0'; ++character) {
        uint32_t digit;

        if (*character >= '0' && *character <= '9') {
            digit = (uint32_t)(*character - '0');
        } else if (*character >= 'a' && *character <= 'f') {
            digit = (uint32_t)(*character - 'a') + 10U;
        } else if (*character >= 'A' && *character <= 'F') {
            digit = (uint32_t)(*character - 'A') + 10U;
        } else {
            return -1;
        }
        if (parsed > (UINT64_MAX - digit) / 16U) {
            return -1;
        }
        parsed = parsed * 16U + digit;
    }
    *value = parsed;
    return 0;
}

static int load_config(const char *path, pixcopy_config_t *config,
                       char *error, size_t error_size)
{
    FILE *file;
    char line[256];
    unsigned int line_number = 0U;
    unsigned int fields = 0U;
    unsigned int seen_fields = 0U;

    memset(config, 0, sizeof(*config));
    file = fopen(path, "r");
    if (file == NULL) {
        set_error(error, error_size, "cannot open config '%s': %s", path,
                  strerror(errno));
        return -1;
    }
    while (fgets(line, sizeof(line), file) != NULL) {
        char *separator;
        char *name;
        char *value;
        char *comment;
        uint32_t parsed;
        unsigned int field_bit = 0U;
        bool recognized = true;

        ++line_number;
        if (strchr(line, '\n') == NULL && !feof(file)) {
            set_error(error, error_size, "config line %u is too long",
                      line_number);
            (void)fclose(file);
            return -1;
        }
        comment = strchr(line, '#');
        if (comment != NULL) {
            *comment = '\0';
        }
        name = trim(line);
        if (*name == '\0') {
            continue;
        }
        separator = strchr(name, ':');
        if (separator == NULL) {
            set_error(error, error_size, "config line %u lacks ':'",
                      line_number);
            (void)fclose(file);
            return -1;
        }
        *separator = '\0';
        name = trim(name);
        value = trim(separator + 1);
        size_t name_length = strlen(name);
        if (name_length < 2U || name[0] != '[' ||
            name[name_length - 1U] != ']') {
            set_error(error, error_size, "config line %u has invalid key",
                      line_number);
            (void)fclose(file);
            return -1;
        }
        name[name_length - 1U] = '\0';
        ++name;
        if (parse_decimal(value, &parsed) != 0) {
            set_error(error, error_size, "config line %u has invalid decimal",
                      line_number);
            (void)fclose(file);
            return -1;
        }
        if (strcmp(name, "SOURCE X PIXELS") == 0) {
            field_bit = 1U << 0;
            config->source_width = parsed;
        } else if (strcmp(name, "SOURCE Y PIXELS") == 0) {
            field_bit = 1U << 1;
            config->source_height = parsed;
        } else if (strcmp(name, "DESTINATION X PIXELS") == 0) {
            field_bit = 1U << 2;
            config->destination_width = parsed;
        } else if (strcmp(name, "DESTINATION Y PIXELS") == 0) {
            field_bit = 1U << 3;
            config->destination_height = parsed;
        } else if (strcmp(name, "ANGLE") == 0) {
            field_bit = 1U << 4;
            config->rotation_degrees = parsed;
        } else if (strcmp(name, "INTERVAL") == 0) {
            field_bit = 1U << 5;
            config->interval_ms = parsed;
        } else {
            recognized = false;
        }
        if (recognized) {
            if ((seen_fields & field_bit) != 0U) {
                set_error(error, error_size,
                          "config line %u duplicates a parameter",
                          line_number);
                (void)fclose(file);
                return -1;
            }
            seen_fields |= field_bit;
            ++fields;
        } else {
            set_error(error, error_size, "config line %u has unknown parameter",
                      line_number);
            (void)fclose(file);
            return -1;
        }
    }
    if (ferror(file) != 0 || fclose(file) != 0) {
        set_error(error, error_size, "cannot read config '%s'", path);
        return -1;
    }
    if (fields != 6U || pixcopy_validate_config(config, error, error_size) != 0) {
        if (fields != 6U) {
            set_error(error, error_size, "config must contain six parameters");
        }
        return -1;
    }
    return 0;
}

static void usage(const char *program)
{
    fprintf(stderr,
            "Usage: %s --source FILE --destination-address 0xADDRESS\n",
            program);
}

int main(int argc, char **argv)
{
    const char *source_path = NULL;
    uint64_t destination_address = 0U;
    bool destination_address_set = false;
    pixcopy_config_t config;
    char error[256];
    int source_fd = -1;
    int destination_fd = -1;
    uint8_t *source = MAP_FAILED;
    uint8_t *destination = MAP_FAILED;
    uint8_t *destination_mapping = MAP_FAILED;
    size_t source_size;
    size_t destination_size;
    size_t destination_mapping_size;
    size_t destination_page_offset;
    uint64_t destination_page_address;
    long page_size;
    struct stat source_stat;
    int result = EXIT_FAILURE;

    for (int argument = 1; argument < argc; ++argument) {
        if (strcmp(argv[argument], "--source") == 0 &&
                   argument + 1 < argc) {
            source_path = argv[++argument];
        } else if (strcmp(argv[argument], "--destination-address") == 0 &&
                   argument + 1 < argc &&
                   parse_hex_address(argv[argument + 1],
                                     &destination_address) == 0) {
            ++argument;
            destination_address_set = true;
        } else {
            usage(argv[0]);
            return EXIT_FAILURE;
        }
    }
    if (source_path == NULL || !destination_address_set ||
        destination_address % PIXEL_BYTES != 0U) {
        usage(argv[0]);
        return EXIT_FAILURE;
    }
    if (load_config(CONFIG_PATH, &config, error, sizeof(error)) != 0) {
        fprintf(stderr, "PixCopyProc: %s\n", error);
        return EXIT_FAILURE;
    }
    if (!multiply_size((size_t)config.source_width,
                       (size_t)config.source_height, &source_size) ||
        !multiply_size(source_size, PIXEL_BYTES, &source_size) ||
        !multiply_size((size_t)config.destination_width,
                       (size_t)config.destination_height, &destination_size) ||
        !multiply_size(destination_size, PIXEL_BYTES, &destination_size)) {
        fprintf(stderr, "PixCopyProc: frame size overflows size_t\n");
        return EXIT_FAILURE;
    }
    page_size = sysconf(_SC_PAGESIZE);
    if (page_size <= 0) {
        fprintf(stderr, "PixCopyProc: cannot determine page size\n");
        return EXIT_FAILURE;
    }
    destination_page_address =
        destination_address - destination_address % (uint64_t)page_size;
    destination_page_offset =
        (size_t)(destination_address - destination_page_address);
    if (destination_page_address > (uint64_t)INT64_MAX ||
        destination_size > SIZE_MAX - destination_page_offset) {
        fprintf(stderr, "PixCopyProc: destination address range is invalid\n");
        return EXIT_FAILURE;
    }
    destination_mapping_size = destination_page_offset + destination_size;
    if ((uint64_t)destination_mapping_size >
        (uint64_t)INT64_MAX - destination_page_address) {
        fprintf(stderr, "PixCopyProc: destination address range is invalid\n");
        return EXIT_FAILURE;
    }

    source_fd = open(source_path, O_RDONLY);
    destination_fd = open(PHYSICAL_MEMORY_PATH, O_RDWR | O_SYNC);
    if (source_fd < 0 || destination_fd < 0) {
        fprintf(stderr, "PixCopyProc: cannot open source or /dev/mem: %s\n",
                strerror(errno));
        goto cleanup;
    }
    if (fstat(source_fd, &source_stat) != 0) {
        fprintf(stderr, "PixCopyProc: cannot inspect source: %s\n",
                strerror(errno));
        goto cleanup;
    }
    if (S_ISREG(source_stat.st_mode) &&
        (uintmax_t)source_stat.st_size < source_size) {
        fprintf(stderr, "PixCopyProc: source file is smaller than the frame\n");
        goto cleanup;
    }
    source = mmap(NULL, source_size, PROT_READ, MAP_SHARED, source_fd, 0);
    destination_mapping =
        mmap(NULL, destination_mapping_size, PROT_READ | PROT_WRITE,
             MAP_SHARED, destination_fd, (off_t)destination_page_address);
    if (source == MAP_FAILED || destination_mapping == MAP_FAILED) {
        fprintf(stderr, "PixCopyProc: mmap failed: %s\n", strerror(errno));
        goto cleanup;
    }
    destination = destination_mapping + destination_page_offset;
    if (signal(SIGINT, handle_signal) == SIG_ERR ||
        signal(SIGTERM, handle_signal) == SIG_ERR) {
        fprintf(stderr, "PixCopyProc: cannot install signal handler\n");
        goto cleanup;
    }
    while (!stop_requested) {
        if (pixcopy_copy_frame(&config, source, destination, source_size,
                               destination_size, error, sizeof(error)) != 0) {
            fprintf(stderr, "PixCopyProc: %s\n", error);
            goto cleanup;
        }
        struct timespec delay = {
            .tv_sec = (time_t)(config.interval_ms / 1000U),
            .tv_nsec = (long)(config.interval_ms % 1000U) * 1000000L
        };
        while (!stop_requested && nanosleep(&delay, &delay) != 0) {
            if (errno != EINTR) {
                fprintf(stderr, "PixCopyProc: nanosleep failed: %s\n",
                        strerror(errno));
                goto cleanup;
            }
        }
    }
    result = EXIT_SUCCESS;

cleanup:
    if (source != MAP_FAILED) {
        (void)munmap(source, source_size);
    }
    if (destination_mapping != MAP_FAILED) {
        (void)munmap(destination_mapping, destination_mapping_size);
    }
    if (source_fd >= 0) {
        (void)close(source_fd);
    }
    if (destination_fd >= 0) {
        (void)close(destination_fd);
    }
    return result;
}
