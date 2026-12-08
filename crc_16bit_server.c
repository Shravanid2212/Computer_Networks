#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#define PORT 8080

void divide(char data[], char remainder[])
{
    char key[] = "1101";
    char temp[20];
    strcpy(temp, data);

    for (int i = 0; i < 16; i++)
    {
        if (temp[i] == '1')
        {
            for (int j = 0; j < 4; j++)
                temp[i+j] = (temp[i+j] == key[j]) ? '0' : '1';
        }
    }
    strcpy(remainder, temp + 16);
}

int main()
{
    char received[20], remainder[4];
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) { perror("Socket failed"); return 1; }

    struct sockaddr_in server = {0};
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(server_fd, (struct sockaddr *)&server, sizeof(server)) < 0 ||
        listen(server_fd, 5) < 0)
    {
        perror("Bind or listen failed");
        close(server_fd);
        return 1;
    }
    printf("Waiting for client...\n");
    int client_fd = accept(server_fd, NULL, NULL);
    if (client_fd < 0)
    {
        perror("Accept failed");
        close(server_fd);
        return 1;
    }

    if (recv(client_fd, received, 19, MSG_WAITALL) != 19)
    {
        printf("Incomplete codeword.\n");
        close(client_fd);
        close(server_fd);
        return 1;
    }
    received[19] = '\0';
    if (strspn(received, "01") != 19)
    {
        printf("Invalid binary codeword.\n");
        close(client_fd);
        close(server_fd);
        return 1;
    }

    divide(received, remainder);
    printf("Key             : 1101\n");
    printf("Received Data   : %s\n", received);
    printf("CRC Remainder   : %s\n", remainder);

    if (strcmp(remainder, "000") == 0)
        printf("NO ERROR DETECTED\n");
    else
        printf("ERROR DETECTED IN DATA\n");

    close(client_fd);
    close(server_fd);
    return 0;
}
