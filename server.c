#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/select.h>

#define PORT 9000
#define MAX_CLIENTS 64
#define MAX_TOPICS 50
#define BUFFER_SIZE 1024

typedef struct
{
    char name[50];
    int subscribers[MAX_CLIENTS];
    int sub_count;
} Topic;

Topic topics[MAX_TOPICS];
int topic_count = 0;

void removeClient(int clients[], int *numClients, int index)
{
    int client_socket = clients[index];

    for (int i = 0; i < topic_count; i++)
    {
        for (int j = 0; j < topics[i].sub_count; j++)
        {
            if (topics[i].subscribers[j] == client_socket)
            {
                for (int k = j; k < topics[i].sub_count - 1; k++)
                {
                    topics[i].subscribers[k] = topics[i].subscribers[k + 1];
                }
                topics[i].sub_count--;
                break;
            }
        }
    }

    close(client_socket);

    for (int i = index; i < *numClients - 1; i++)
    {
        clients[i] = clients[i + 1];
    }
    (*numClients)--;
}

int main()
{
    int listener;
    struct sockaddr_in addr;
    fd_set fdread;
    int clients[MAX_CLIENTS];
    int numClients = 0;

    listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listener == -1)
    {
        perror("socket() failed");
        return 1;
    }

    int opt = 1;
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(PORT);

    if (bind(listener, (struct sockaddr *)&addr, sizeof(addr)))
    {
        perror("bind() failed");
        return 1;
    }

    if (listen(listener, 5))
    {
        perror("listen() failed");
        return 1;
    }

    printf("Server Pub/Sub dang lang nghe o cong %d...\n", PORT);

    char buffer[BUFFER_SIZE];
    char cmd[10], topic_name[50], msg[BUFFER_SIZE];

    while (1)
    {
        FD_ZERO(&fdread);
        FD_SET(listener, &fdread);
        int maxdp = listener + 1;

        for (int i = 0; i < numClients; i++)
        {
            FD_SET(clients[i], &fdread);
            if (clients[i] + 1 > maxdp)
            {
                maxdp = clients[i] + 1;
            }
        }

        int ret = select(maxdp, &fdread, NULL, NULL, NULL);
        if (ret < 0)
        {
            perror("select() failed");
            return 1;
        }

        if (FD_ISSET(listener, &fdread))
        {
            int client = accept(listener, NULL, NULL);
            if (client != -1)
            {
                if (numClients < MAX_CLIENTS)
                {
                    clients[numClients++] = client;
                    printf("[+] Client moi ket noi: %d\n", client);
                }
                else
                {
                    char *reject = "Server day. Tu choi ket noi.\n";
                    send(client, reject, strlen(reject), 0);
                    close(client);
                }
            }
        }

        for (int i = 0; i < numClients; i++)
        {
            if (FD_ISSET(clients[i], &fdread))
            {
                memset(buffer, 0, BUFFER_SIZE);
                ret = recv(clients[i], buffer, sizeof(buffer) - 1, 0);

                if (ret <= 0)
                {
                    printf("[-] Client %d ngat ket noi\n", clients[i]);
                    removeClient(clients, &numClients, i);
                    i--;
                    continue;
                }

                buffer[strcspn(buffer, "\r\n")] = 0;
                if (strlen(buffer) == 0)
                    continue;

                int parsed = sscanf(buffer, "%s %s %[^\n]", cmd, topic_name, msg);

                if (strcmp(cmd, "SUB") == 0 && parsed >= 2)
                {
                    int topic_idx = -1;
                    for (int t = 0; t < topic_count; t++)
                    {
                        if (strcmp(topics[t].name, topic_name) == 0)
                        {
                            topic_idx = t;
                            break;
                        }
                    }
                    if (topic_idx == -1 && topic_count < MAX_TOPICS)
                    {
                        topic_idx = topic_count++;
                        strcpy(topics[topic_idx].name, topic_name);
                        topics[topic_idx].sub_count = 0;
                    }
                    if (topic_idx != -1)
                    {
                        int already_subbed = 0;
                        for (int k = 0; k < topics[topic_idx].sub_count; k++)
                        {
                            if (topics[topic_idx].subscribers[k] == clients[i])
                                already_subbed = 1;
                        }
                        if (!already_subbed && topics[topic_idx].sub_count < MAX_CLIENTS)
                        {
                            topics[topic_idx].subscribers[topics[topic_idx].sub_count++] = clients[i];
                        }
                    }
                    char response[100];
                    sprintf(response, "OK: Da dang ky nhan tin tu '%s'\n", topic_name);
                    send(clients[i], response, strlen(response), 0);
                }
                else if (strcmp(cmd, "UNSUB") == 0 && parsed >= 2)
                {
                    for (int t = 0; t < topic_count; t++)
                    {
                        if (strcmp(topics[t].name, topic_name) == 0)
                        {
                            for (int j = 0; j < topics[t].sub_count; j++)
                            {
                                if (topics[t].subscribers[j] == clients[i])
                                {
                                    for (int k = j; k < topics[t].sub_count - 1; k++)
                                    {
                                        topics[t].subscribers[k] = topics[t].subscribers[k + 1];
                                    }
                                    topics[t].sub_count--;
                                    break;
                                }
                            }
                            break;
                        }
                    }
                    char response[100];
                    sprintf(response, "OK: Da huy dang ky '%s'\n", topic_name);
                    send(clients[i], response, strlen(response), 0);
                }
                else if (strcmp(cmd, "PUB") == 0 && parsed == 3)
                {
                    int count = 0;
                    for (int t = 0; t < topic_count; t++)
                    {
                        if (strcmp(topics[t].name, topic_name) == 0)
                        {
                            char forward_msg[BUFFER_SIZE + 100];
                            sprintf(forward_msg, "[%s] %s\n", topic_name, msg);

                            for (int j = 0; j < topics[t].sub_count; j++)
                            {
                                send(topics[t].subscribers[j], forward_msg, strlen(forward_msg), 0);
                                count++;
                            }
                            break;
                        }
                    }
                    char response[100];
                    sprintf(response, "OK: Da chuyen tin nhan toi %d nguoi.\n", count);
                    send(clients[i], response, strlen(response), 0);
                }
                else
                {
                    char *error_msg = "LOI: Sai cu phap hoac thieu tham so.\n";
                    send(clients[i], error_msg, strlen(error_msg), 0);
                }
            }
        }
    }

    close(listener);
    return 0;
}