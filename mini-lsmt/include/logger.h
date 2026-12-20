#ifndef LOGGER_H
#define LOGGER_H

#include <stdio.h>

#define LOG_INFO(...) \
    do { \
        fprintf(stderr, "[INFO] "); \
        fprintf(stderr, __VA_ARGS__); \
        fprintf(stderr, "\n"); \
    } while (0)

#define LOG_ERROR(...) \
    do { \
        fprintf(stderr, "[ERROR] "); \
        fprintf(stderr, __VA_ARGS__); \
        fprintf(stderr, "\n"); \
    } while (0)

#endif