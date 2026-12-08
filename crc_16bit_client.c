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
    char data[100], appended[20], remainder[4], transmitted[20];

    printf("Enter 16 data bits: ");
    if (scanf("%99s", data) != 1 || strlen(data) != 16 ||
        strspn(data, "01") != 16)
    {
        printf("Invalid binary input.\n");
        return 1;
    }

    strcpy(appended, data);
    strcat(appended, "000");
    divide(appended, remainder);
    strcpy(transmitted, data);
    strcat(transmitted, remainder);

    printf("Key             : 1101\n");
    printf("Original Data   : %s\n", data);
    printf("Appended Data   : %s\n", appended);
    printf("CRC Remainder   : %s\n", remainder);
    printf("Transmitted Data: %s\n", transmitted);

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) { perror("Socket failed"); return 1; }

    struct sockaddr_in server = {0};
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(sock, (struct sockaddr *)&server, sizeof(server)) < 0)
    {
        perror("Connection failed");
        close(sock);
        return 1;
    }

    if (send(sock, transmitted, 19, 0) != 19)
    {
        perror("Send failed or incomplete");
        close(sock);
        return 1;
    }
    printf("Data sent successfully.\n");
    close(sock);
    return 0;
}
