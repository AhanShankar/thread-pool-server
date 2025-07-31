#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <errno.h>
#include <unistd.h>
#include <getopt.h>
#include "queue.h"
#include "logger.h"

const int PORT = 8080;
const size_t MAX_MESSAGE_LENGTH = 10;
const size_t DEFAULT_THREAD_POOL_SIZE = 4;
const size_t DEFAULT_QUEUE_SIZE = 10;

size_t g_thread_pool_size = DEFAULT_THREAD_POOL_SIZE;
size_t g_queue_size = DEFAULT_QUEUE_SIZE;

void print_usage(const char *program_name)
{
    printf("Usage: %s [OPTIONS]\n", program_name);
    printf("Options:\n");
    printf("  -t, --threads SIZE    Number of worker threads (default: %zu)\n", DEFAULT_THREAD_POOL_SIZE);
    printf("  -q, --queue SIZE      Internal worker queue size (default: %zu)\n", DEFAULT_QUEUE_SIZE);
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

char *reverse_message(char *message)
{
    int length = strlen(message);
    char *reversed_message = malloc(length + 1);
    for (int i = 0; i < length; i++)
    {
        reversed_message[i] = message[length - i - 1];
    }
    reversed_message[length] = '\0';
    return reversed_message;
}
void print_bytes(char *message, int length)
{
    for (int i = 0; i < length; i++)
    {
        printf("%d ", message[i]);
    }
}
void handle_request(int client_socket)
{
    char *buffer = malloc(MAX_MESSAGE_LENGTH);
    int bytes_received = 0;
    int total_bytes_received = 0;
    int total_bytes_sent = 0;

    LOG_DEBUG_MSG("REQUEST", "Starting to handle request for socket %d", client_socket);

    while ((bytes_received = recv(client_socket, buffer, MAX_MESSAGE_LENGTH, 0)) > 0)
    {
        total_bytes_received += bytes_received;
        char *reversed_message = reverse_message(buffer);
        int bytes_sent = send(client_socket, reversed_message, MAX_MESSAGE_LENGTH, 0);
        if (bytes_sent > 0)
        {
            total_bytes_sent += bytes_sent;
        }
        memset(buffer, 0, MAX_MESSAGE_LENGTH);
        free(reversed_message);
    }

    if (bytes_received < 0)
    {
        LOG_ERROR_MSG("REQUEST", "Error receiving data: %s", strerror(errno));
    }

    LOG_DEBUG_MSG("REQUEST", "Request processed: socket=%d, bytes_in=%d, bytes_out=%d",
                  client_socket, total_bytes_received, total_bytes_sent);
    LOG_INFO_MSG("CONNECTION", "Client disconnected: socket=%d", client_socket);
    close(client_socket);
    free(buffer);
}

void *worker_function(void *args)
{
    pthread_t thread_id = pthread_self();
    LOG_DEBUG_MSG("WORKER", "Worker started: thread_id=%lu", (unsigned long)thread_id);

    while (1)
    {
        LOG_DEBUG_MSG("WORKER", "Worker thread %lu waiting for work", (unsigned long)thread_id);
        int client_socket = dequeue();
        LOG_DEBUG_MSG("WORKER", "Worker thread %lu got client socket %d", (unsigned long)thread_id, client_socket);
        handle_request(client_socket);
    }
    return NULL;
}

void init_thread_pool(size_t count)
{
    LOG_INFO_MSG("THREAD_POOL", "Initializing thread pool with %zu threads", count);

    for (int i = 0; i < count; i++)
    {
        pthread_t thread_id;
        int result = pthread_create(&thread_id, NULL, worker_function, NULL);
        if (result != 0)
        {
            LOG_ERROR_MSG("THREAD_POOL", "Thread creation failed: %s", strerror(result));
            fprintf(stderr, "Thread creation failed: %s\n", strerror(result));
        }
        else
        {
            LOG_DEBUG_MSG("THREAD_POOL", "Created worker thread %d with ID %lu", i, (unsigned long)thread_id);
        }
        pthread_detach(thread_id);
    }

    LOG_INFO_MSG("THREAD_POOL", "Thread pool initialization complete");
}
int main(int argc, char *argv[])
{
    parse_arguments(argc, argv);
    logger_init("server.log");
    logger_set_level(LOG_DEBUG);

    LOG_INFO_MSG("MAIN", "=== Server Starting ===");
    LOG_INFO_MSG("SERVER", "Server starting on port %d with thread pool size %zu", PORT, g_thread_pool_size);
    
    init_queue(g_queue_size);
    LOG_INFO_MSG("MAIN", "Queue initialized with size %zu", g_queue_size);
    
    init_thread_pool(g_thread_pool_size);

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