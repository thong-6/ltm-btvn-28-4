#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/select.h>

#define SERVER_IP "127.0.0.1"
#define PORT 9000
#define BUFFER_SIZE 1024

int main()
{
    int client_sock;
    struct sockaddr_in server_addr;
    char buffer[BUFFER_SIZE];
    fd_set fdread;

    client_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (client_sock == -1)
    {
        perror("Khong the tao socket");
        return 1;
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr(SERVER_IP);
    server_addr.sin_port = htons(PORT);

    if (connect(client_sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1)
    {
        perror("Khong the ket noi toi Server");
        return 1;
    }

    printf("Da ket noi toi Server Pub/Sub!\n");
    printf("Cac lenh ho tro:\n");
    printf(" + SUB <topic>\n");
    printf(" + UNSUB <topic>\n");
    printf(" + PUB <topic> <msg>\n");
    printf("----------------------------------------\n");

    while (1)
    {
        FD_ZERO(&fdread);
        FD_SET(STDIN_FILENO, &fdread);
        FD_SET(client_sock, &fdread);

        int maxdp = client_sock + 1;

        if (select(maxdp, &fdread, NULL, NULL, NULL) < 0)
        {
            perror("select() loi");
            break;
        }

        if (FD_ISSET(STDIN_FILENO, &fdread))
        {
            memset(buffer, 0, BUFFER_SIZE);
            if (fgets(buffer, BUFFER_SIZE, stdin) != NULL)
            {
                if (strncmp(buffer, "exit", 4) == 0)
                    break;

                send(client_sock, buffer, strlen(buffer), 0);
            }
        }

        if (FD_ISSET(client_sock, &fdread))
        {
            memset(buffer, 0, BUFFER_SIZE);
            int bytes_received = recv(client_sock, buffer, BUFFER_SIZE - 1, 0);

            if (bytes_received <= 0)
            {
                printf("Server da dong ket noi.\n");
                break;
            }

            printf(">> %s", buffer);
        }
    }

    close(client_sock);
    return 0;
}