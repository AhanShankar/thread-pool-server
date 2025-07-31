#ifndef LOGGER_H
#define LOGGER_H

#include <stdio.h>
#include <pthread.h>

typedef enum {
    LOG_DEBUG = 0,
    LOG_INFO = 1,
    LOG_WARN = 2,
    LOG_ERROR = 3
} log_level_t;

// Initialize the logger
void logger_init(const char *log_file);

// Initialize the logger with immediate write option
void logger_init_with_options(const char *log_file, int immediate_writes);

// Set minimum log level (messages below this level won't be logged)
void logger_set_level(log_level_t level);

// Core logging function
void logger_log(log_level_t level, const char *component, const char *format, ...);

// Convenience macros for different log levels
#define LOG_DEBUG_MSG(component, ...) logger_log(LOG_DEBUG, component, __VA_ARGS__)
#define LOG_INFO_MSG(component, ...) logger_log(LOG_INFO, component, __VA_ARGS__)
#define LOG_WARN_MSG(component, ...) logger_log(LOG_WARN, component, __VA_ARGS__)
#define LOG_ERROR_MSG(component, ...) logger_log(LOG_ERROR, component, __VA_ARGS__)

// Cleanup function
void logger_cleanup();

#endif 