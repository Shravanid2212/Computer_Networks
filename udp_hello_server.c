#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int main()
{
    int sock;
    struct sockaddr_in server_addr, client_addr;
    socklen_t len = sizeof(client_addr);
    char buffer[1024] = {0};

    // Create UDP socket
    sock = socket(AF_INET, SOCK_DGRAM, 0);

    // Configure server address
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8080);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    // Bind socket
    bind(sock, (struct sockaddr *)&server_addr,
         sizeof(server_addr));

    printf("Waiting for message...\n");

    // Receive message
    recvfrom(sock, buffer, sizeof(buffer) - 1, 0,
             (struct sockaddr *)&client_addr, &len);

    printf("Message received: %s\n", buffer);

    // Close socket
    close(sock);

    return 0;
}
