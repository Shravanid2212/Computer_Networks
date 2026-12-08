#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <errno.h>
#include <signal.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/stat.h>

#define PORT 9020
#define CHUNK_SIZE 1024

int main(void)
{
    char filename[256], path[300], buffer[CHUNK_SIZE];
    uint64_t total, received = 0;
    int client = -1, result = 1;
    FILE *fp = NULL;
    signal(SIGPIPE, SIG_IGN);

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) { perror("socket"); return 1; }
    int opt = 1;
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = INADDR_ANY;
    if (bind(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0 ||
        listen(sock, 5) < 0) goto cleanup;

    if (mkdir("received_files", 0755) < 0 && errno != EEXIST)
        goto cleanup;

    printf("Waiting for sender...\n");
    client = accept(sock, NULL, NULL);
    if (client < 0) goto cleanup;

    // Receive filename and file size.
    if (recv(client, filename, sizeof(filename), MSG_WAITALL) != sizeof(filename) ||
        recv(client, &total, sizeof(total), MSG_WAITALL) != sizeof(total))
        goto cleanup;

    // Reject invalid names and directory paths.
    if (!memchr(filename, '\0', sizeof(filename)) || !filename[0] ||
        strchr(filename, '/') || strchr(filename, '\\') ||
        !strcmp(filename, ".") || !strcmp(filename, "..")) goto cleanup;

    snprintf(path, sizeof(path), "received_files/%s", filename);
    fp = fopen(path, "wb");
    if (!fp) goto cleanup;

    printf("Receiving: %s (%llu bytes)\n", filename, (unsigned long long)total);
    while (received < total) {
        size_t wanted = total - received < sizeof(buffer)
                        ? (size_t)(total - received) : sizeof(buffer);
        ssize_t n = recv(client, buffer, wanted, 0);
        if (n <= 0 || fwrite(buffer, 1, n, fp) != (size_t)n) goto cleanup;
        received += n;
        printf("\rReceived: %llu / %llu bytes", (unsigned long long)received,
               (unsigned long long)total);
        fflush(stdout);
    }

    // Confirm EOF and successful file closing before acknowledging.
    if (recv(client, buffer, 1, 0) != 0) goto cleanup;
    int status = fclose(fp);
    fp = NULL;
    if (status != 0) goto cleanup;
    result = 0;
    printf("\nFile saved successfully: %s\n", path);

cleanup:
    if (fp) fclose(fp);
    if (client >= 0) {
        if (send(client, result ? "N" : "Y", 1, 0) != 1)
            fprintf(stderr, "Could not send acknowledgment.\n");
        close(client);
    }
    if (result) fprintf(stderr, "\nFile receiving failed.\n");
    close(sock);
    return result;
}
