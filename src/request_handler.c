#include <errno.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <string.h>
#include <unistd.h>
#include "constants.h"
#include "logger.h"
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
        LOG_ERROR_MSG("REQUEST", "Error receiving data: %s", strerror(errno));

    LOG_DEBUG_MSG("REQUEST", "Request processed: socket=%d, bytes_in=%d, bytes_out=%d",
                  client_socket, total_bytes_received, total_bytes_sent);
    LOG_INFO_MSG("CONNECTION", "Client disconnected: socket=%d", client_socket);
    close(client_socket);
    free(buffer);
}
