#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <getopt.h>
#include "queue.h"
#include "logger.h"
#include "constants.h"
#include "threadpool_manager.h"

size_t g_thread_pool_size = MIN_THREADS;
size_t g_queue_size = DEFAULT_QUEUE_SIZE;

void print_usage(const char *program_name)
{
    printf("Usage: %s [OPTIONS]\n", program_name);
    printf("Options:\n");
    printf("  -t, --threads SIZE    Number of worker threads (default: %d)\n", MIN_THREADS);
    printf("  -q, --queue SIZE      Internal worker queue size (default: %d)\n", DEFAULT_QUEUE_SIZE);
    printf("  -h, --help           Show this help message\n");
    printf("\nExample:\n");
    printf("  %s -t 8 -q 20\n", program_name);
}

void parse_arguments(int argc, char *argv[])
{
    int c;
    struct option long_options[] = {
        {"threads", required_argument, 0, 't'},
        {"queue", required_argument, 0, 'q'},
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}};

    while ((c = getopt_long(argc, argv, "t:q:h", long_options, NULL)) != -1)
    {
        switch (c)
        {
        case 't':
            g_thread_pool_size = atoi(optarg);
            if (g_thread_pool_size <= 0)
            {
                fprintf(stderr, "Error: Thread pool size must be greater than 0\n");
                exit(1);
            }
            break;
        case 'q':
            g_queue_size = atoi(optarg);
            if (g_queue_size <= 0)
            {
                fprintf(stderr, "Error: Queue size must be greater than 0\n");
                exit(1);
            }
            break;
        case 'h':
            print_usage(argv[0]);
            exit(0);
            break;
        case '?':
            print_usage(argv[0]);
            exit(1);
            break;
        default:
            abort();
        }
    }
}

int main(int argc, char *argv[])
{
    parse_arguments(argc, argv);
    logger_init_with_options("server.log", 1); // Enable immediate writes
    logger_set_level(LOG_DEBUG);

    LOG_INFO_MSG("MAIN", "=== Server Starting ===");
    LOG_INFO_MSG("SERVER", "Server starting on port %d with thread pool size %zu", PORT, g_thread_pool_size);

    init_queue(g_queue_size);
    LOG_INFO_MSG("MAIN", "Queue initialized with size %zu", g_queue_size);

    init_thread_pool(g_thread_pool_size);
    start_scaling_monitor();

    int server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == -1)
    {
        LOG_ERROR_MSG("MAIN", "Failed to create socket: %s", strerror(errno));
        perror("socket");
        return 1;
    }
    LOG_INFO_MSG("MAIN", "Server socket created: %d", server_socket);

    struct sockaddr_in server_address;
    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(PORT);
    server_address.sin_addr.s_addr = INADDR_ANY;

    int opt = 1;
    if (setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
    {
        perror("setsockopt(SO_REUSEADDR)");
        exit(EXIT_FAILURE);
    }
    if (bind(server_socket, (struct sockaddr *)&server_address, sizeof(server_address)) == -1)
    {
        LOG_ERROR_MSG("MAIN", "Failed to bind socket: %s", strerror(errno));
        perror("bind");
        return 1;
    }
    LOG_INFO_MSG("MAIN", "Socket bound to port %d", PORT);

    if (listen(server_socket, 10) == -1)
    {
        LOG_ERROR_MSG("MAIN", "Failed to listen on socket: %s", strerror(errno));
        perror("listen");
        return 1;
    }
    LOG_INFO_MSG("MAIN", "Server listening for connections (backlog: %zu)", g_queue_size);

    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);

    while (1)
    {
        int client_socket = accept(server_socket, (struct sockaddr *)&client_addr, &client_len);
        if (client_socket == -1)
        {
            LOG_ERROR_MSG("MAIN", "Failed to accept connection: %s", strerror(errno));
            continue;
        }

        LOG_INFO_MSG("CONNECTION", "Client connected: socket=%d", client_socket);
        enqueue(client_socket);
    }

    logger_cleanup();
}