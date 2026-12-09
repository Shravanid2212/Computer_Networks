#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int main()
{
    int sock;
    struct sockaddr_in server_addr;
    char message[] = "Hello";

    // Create UDP socket
    sock = socket(AF_INET, SOCK_DGRAM, 0);

    // Configure server address
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8080);
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    // Send message directly to server
    sendto(sock, message, strlen(message), 0,
           (struct sockaddr *)&server_addr,
           sizeof(server_addr));

    printf("Message sent: %s\n", message);

    // Close socket
    close(sock);

    return 0;
}
