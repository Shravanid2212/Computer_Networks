#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int main()
{
    int sock;
    struct sockaddr_in server_addr;
    char message[] = "Hello";

    // Create socket
    sock = socket(AF_INET, SOCK_STREAM, 0);

    // Configure server address
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8080);
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    // Connect to server
    connect(sock, (struct sockaddr *)&server_addr,
            sizeof(server_addr));

    // Send message
    send(sock, message, strlen(message), 0);

    printf("Message sent: %s\n", message);

    // Close socket
    close(sock);

    return 0;
}
