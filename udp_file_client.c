
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080
#define BUFFER_SIZE 1024

int main(int argc, char *argv[])
{
    int sockfd;
    struct sockaddr_in server_addr;
    char buffer[BUFFER_SIZE];
    FILE *fp;
    size_t bytes_read;
    unsigned long long filesize;
    char size_str[32];

    if (argc != 3) {
        printf("Usage: %s <server_IP> <filename>\n", argv[0]);
        return 1;
    }

    // Open file in binary mode
    fp = fopen(argv[2], "rb");

    if (fp == NULL) {
        perror("File opening failed");
        return 1;
    }

    // Get file size
    if (fseek(fp, 0, SEEK_END) != 0) {
        perror("File seek failed");
        fclose(fp);
        return 1;
    }

    filesize = (unsigned long long)ftell(fp);

    rewind(fp);

    // Create UDP socket
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);

    if (sockfd < 0) {
        perror("Socket creation failed");
        fclose(fp);
        exit(1);
    }

    // Configure server address
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);

    if (inet_pton(AF_INET, argv[1],
                  &server_addr.sin_addr) != 1) {
        printf("Invalid server IP address\n");
        fclose(fp);
        close(sockfd);
        return 1;
    }

    // Send filename
    sendto(sockfd, argv[2], strlen(argv[2]) + 1, 0,
           (struct sockaddr *)&server_addr,
           sizeof(server_addr));

    // Send file size
    snprintf(size_str, sizeof(size_str), "%llu", filesize);

    sendto(sockfd, size_str, strlen(size_str) + 1, 0,
           (struct sockaddr *)&server_addr,
           sizeof(server_addr));

    printf("Sending file: %s\n", argv[2]);

    // Read and send file data
    while ((bytes_read = fread(buffer, 1,
                               sizeof(buffer), fp)) > 0) {

        if (sendto(sockfd, buffer, bytes_read, 0,
                   (struct sockaddr *)&server_addr,
                   sizeof(server_addr)) < 0) {
            perror("File sending failed");
            fclose(fp);
            close(sockfd);
            return 1;
        }

        usleep(1000);
    }

    if (ferror(fp)) {
        perror("File reading failed");
        fclose(fp);
        close(sockfd);
        return 1;
    }

    printf("File sent successfully!\n");

    fclose(fp);
    close(sockfd);

    return 0;
}