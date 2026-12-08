#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int main()
{
    int server_fd, client_fd;
    struct sockaddr_in server_addr;
    char buffer[1024] = {0};

    // Create socket
    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    // Configure server address
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8080);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    // Bind socket
    bind(server_fd, (struct sockaddr *)&server_addr,
         sizeof(server_addr));

    // Listen for connections
    listen(server_fd, 5);

    printf("Waiting for client...\n");

    // Accept client connection
    client_fd = accept(server_fd, NULL, NULL);

    // Receive message
    recv(client_fd, buffer, sizeof(buffer) - 1, 0);

    printf("Message received: %s\n", buffer);

    // Close sockets
    close(client_fd);
    close(server_fd);

    return 0;
}
