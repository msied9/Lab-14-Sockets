/**********************************************
 *  Filename: Client.c
 *  Description:
 *  Author:Mia Siedentopf
 *  Date: 12/3/26
 *  To run: ./Client (make sure to run Server before running the client)
 **********************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

#define SERVER_IP    "127.0.0.1"   
#define SERVER_PORT  8081
#define MAX          256           

int client_init(const char *ip);
int read_full(int sock, char *buf, int len);
int write_full(int sock, const char *buf, int len);

int sock;

int main(int argc, char *argv[])
{
    char line[200];   
    char request[MAX];
    char reply[MAX];
    int account = 0;

    const char *ip = (argc > 1) ? argv[1] : SERVER_IP;

    if (client_init(ip) < 0)
    {
        return 1;
    }

    while (account <= 0)
    {
        printf("Enter account number: ");
        if (fgets(line, sizeof(line), stdin) == NULL)
        {
            return 0;
        }
        account = atoi(line);
        if (account <= 0)
        {
            printf("Account number must be a positive number\n");
        }
    }

    while (1)   // command loop
    {
        printf("Enter command (withdraw <amount>, deposit <amount>, balance, exit): ");
        if (fgets(line, sizeof(line), stdin) == NULL)
        {
            strcpy(line, "exit");   
        }
        line[strcspn(line, "\n")] = '\0';   

        memset(request, 0, MAX);
        snprintf(request, MAX, "%d %s", account, line);

        if (write_full(sock, request, MAX) < 0)
        {
            perror("write");
            break;
        }

        if (strcmp(line, "exit") == 0)
        {
            break;   
        }

        if (read_full(sock, reply, MAX) <= 0)
        {
            printf("Server closed the connection\n");
            break;
        }
        printf("Server response: %s\n", reply);
    }

    close(sock);
    return 0;
}

int client_init(const char *ip)
{
    struct sockaddr_in server_addr;

    sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock < 0)
    {
        perror("socket");
        return -1;
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);
    if (inet_pton(AF_INET, ip, &server_addr.sin_addr) != 1)
    {
        fprintf(stderr, "Bad IP address: %s\n", ip);
        return -1;
    }

    if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
    {
        perror("connect (is the server running?)");
        return -1;
    }

    return 0;
}

int read_full(int sock, char *buf, int len)
{
    int total = 0;
    while (total < len)
    {
        int n = read(sock, buf + total, len - total);
        if (n <= 0)
        {
            return n;
        }
        total += n;
    }
    return total;
}

int write_full(int sock, const char *buf, int len)
{
    int total = 0;
    while (total < len)
    {
        int n = write(sock, buf + total, len - total);
        if (n < 0)
        {
            return -1;
        }
        total += n;
    }
    return total;
}