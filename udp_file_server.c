
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080
#define BUFFER_SIZE 1024

int main()
{
    int sockfd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_len = sizeof(client_addr);
    char buffer[BUFFER_SIZE];
    char filename[256];
    char outputname[300];
    unsigned long long filesize;
    FILE *fp;
    int received;
    unsigned long long total = 0;

    // Create UDP socket
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);

    if (sockfd < 0) {
        perror("Socket creation failed");
        exit(1);
    }

    // Configure server address
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    // Bind socket
    if (bind(sockfd, (struct sockaddr *)&server_addr,
             sizeof(server_addr)) < 0) {
        perror("Bind failed");
        close(sockfd);
        exit(1);
    }

    printf("UDP Server waiting for file...\n");

    // Receive filename
    received = recvfrom(sockfd, filename, sizeof(filename) - 1,
                        0, (struct sockaddr *)&client_addr,
                        &addr_len);

    if (received <= 0) {
        perror("Filename receiving failed");
        close(sockfd);
        exit(1);
    }

    filename[received] = '\0';

    // Prevent directory traversal
    if (strchr(filename, '/') || strchr(filename, '\\')) {
        printf("Invalid filename\n");
        close(sockfd);
        return 1;
    }

    snprintf(outputname, sizeof(outputname),
             "received_%s", filename);

    printf("Receiving file: %s\n", filename);

    // Receive file size
    received = recvfrom(sockfd, buffer, sizeof(buffer) - 1,
                        0, (struct sockaddr *)&client_addr,
                        &addr_len);

    if (received <= 0) {
        perror("File size receiving failed");
        close(sockfd);
        exit(1);
    }

    buffer[received] = '\0';
    filesize = strtoull(buffer, NULL, 10);

    // Open output file in binary mode
    fp = fopen(outputname, "wb");

    if (fp == NULL) {
        perror("File opening failed");
        close(sockfd);
        exit(1);
    }

    // Receive file data
    while (total < filesize) {

        received = recvfrom(sockfd, buffer, BUFFER_SIZE,
                            0, (struct sockaddr *)&client_addr,
                            &addr_len);

        if (received <= 0) {
            perror("Data receiving failed");
            fclose(fp);
            close(sockfd);
            exit(1);
        }

        if ((unsigned long long)received > filesize - total) {
            printf("Invalid packet size\n");
            fclose(fp);
            close(sockfd);
            exit(1);
        }

        fwrite(buffer, 1, received, fp);
        total += received;
    }

    fclose(fp);

    printf("File received successfully!\n");
    printf("Saved as: %s\n", outputname);

    close(sockfd);

    return 0;
}