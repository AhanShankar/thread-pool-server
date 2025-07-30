#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <stdlib.h>
#include <string.h>
int MAX_MESSAGE_LENGTH = 10;
int OS_CONNECTION_QUEUE_LIMIT = 1;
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
int main()
{
    int server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == -1)
    {
        perror("socket");
        return 1;
    }

    struct sockaddr_in server_address;
    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(8080);
    server_address.sin_addr.s_addr = INADDR_ANY;

    if (bind(server_socket, (struct sockaddr *)&server_address, sizeof(server_address)) == -1)
    {
        perror("bind");
        return 1;
    }
    listen(server_socket, OS_CONNECTION_QUEUE_LIMIT);
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);
    while (1)
    {
        int client_socket = accept(server_socket, (struct sockaddr *)&client_addr, &client_len);
        char *buffer = malloc(MAX_MESSAGE_LENGTH);
        int bytes_received = 0;
        while ((bytes_received = recv(client_socket, buffer, MAX_MESSAGE_LENGTH, 0)) > 0)
        {
            char *reversed_message = reverse_message(buffer);
            send(client_socket, reversed_message, MAX_MESSAGE_LENGTH, 0);
            memset(buffer, 0, MAX_MESSAGE_LENGTH);
            free(reversed_message);
        }
    }
}