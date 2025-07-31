#include "logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdarg.h>
#include <unistd.h>
#include <sys/time.h>
#include <errno.h>
#include <fcntl.h>

static FILE *log_file = NULL;
static log_level_t current_log_level = LOG_INFO;
static pthread_mutex_t log_mutex = PTHREAD_MUTEX_INITIALIZER;
static int immediate_writes_enabled = 1;  // Default to immediate writes

// Log level strings
static const char *level_strings[] = {
    "DEBUG", "INFO", "WARN", "ERROR"
};

// Get current timestamp with microseconds
static void get_timestamp(char *buffer, size_t buffer_size) {
    struct timeval tv;
    struct tm *tm_info;
    
    gettimeofday(&tv, NULL);
    tm_info = localtime(&tv.tv_sec);
    
    strftime(buffer, buffer_size, "%Y-%m-%d %H:%M:%S", tm_info);
    // Append microseconds
    snprintf(buffer + strlen(buffer), buffer_size - strlen(buffer), 
             ".%06d", (int)tv.tv_usec);
}

void logger_init(const char *log_file_path) {
    logger_init_with_options(log_file_path, 1);  // Default to immediate writes
}

void logger_init_with_options(const char *log_file_path, int enable_immediate_writes) {
    pthread_mutex_lock(&log_mutex);
    
    immediate_writes_enabled = enable_immediate_writes;
    
    if (log_file && log_file != stdout && log_file != stderr) {
        fclose(log_file);
    }
    
    if (log_file_path == NULL) {
        log_file = stdout;
    } else {
        log_file = fopen(log_file_path, "a");
        if (!log_file) {
            fprintf(stderr, "Failed to open log file %s: %s\n", 
                   log_file_path, strerror(errno));
            log_file = stdout;
        } else if (immediate_writes_enabled) {
            // Make the log file unbuffered for immediate writes
            setvbuf(log_file, NULL, _IONBF, 0);
        }
    }
    
    pthread_mutex_unlock(&log_mutex);
    
    // Log initialization
    logger_log(LOG_INFO, "LOGGER", "Logger initialized, output: %s, immediate_writes: %s", 
               log_file_path ? log_file_path : "stdout",
               immediate_writes_enabled ? "enabled" : "disabled");
}

void logger_set_level(log_level_t level) {
    pthread_mutex_lock(&log_mutex);
    current_log_level = level;
    pthread_mutex_unlock(&log_mutex);
    
    logger_log(LOG_INFO, "LOGGER", "Log level set to %s", level_strings[level]);
}

void logger_log(log_level_t level, const char *component, const char *format, ...) {
    if (level < current_log_level) {
        return;
    }
    
    pthread_mutex_lock(&log_mutex);
    
    if (!log_file) {
        log_file = stdout;
    }
    
    char timestamp[32];
    get_timestamp(timestamp, sizeof(timestamp));
    
    // Get thread ID
    pthread_t thread_id = pthread_self();
    
    // Print header with metadata
    fprintf(log_file, "[%s] [%s] [%s] [TID:%lu] ", 
            timestamp, level_strings[level], component, (unsigned long)thread_id);
    
    // Print the actual message
    va_list args;
    va_start(args, format);
    vfprintf(log_file, format, args);
    va_end(args);
    
    fprintf(log_file, "\n");
    fflush(log_file);
    
    // Force OS-level flush to ensure immediate write to disk
    if (immediate_writes_enabled && log_file != stdout && log_file != stderr) {
        fsync(fileno(log_file));
    }
    
    pthread_mutex_unlock(&log_mutex);
}

void logger_cleanup() {
    pthread_mutex_lock(&log_mutex);
    
    logger_log(LOG_INFO, "LOGGER", "Logger shutting down");
    
    if (log_file && log_file != stdout && log_file != stderr) {
        fclose(log_file);
        log_file = NULL;
    }
    
    pthread_mutex_unlock(&log_mutex);
} 