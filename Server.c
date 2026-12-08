/**********************************************
 *  Filename: Server.c
 *  Description:
 *  Author:Mia Siedentopf
 *  Date: 12/3/26
 *  To run: ./Server (make sure to run Server before running the client)
 **********************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <signal.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

#define SERVER_PORT    8081
#define MAX            256        
#define MAX_ACCOUNTS   100
#define START_BALANCE  1000.00   
#define LOG_FILE       "transactions.log"

struct account
{
    int number;
    double balance;
};

struct account accounts[MAX_ACCOUNTS];
int num_accounts = 0;

struct sockaddr_in server_addr, client_addr;
int mysock, csock;

int server_init(void);
struct account *find_account(int number);
void log_transaction(int number, const char *text);
int handle_request(const char *request, char *reply);
int read_full(int sock, char *buf, int len);
int write_full(int sock, const char *buf, int len);

int main(void)
{
    char request[MAX];
    char reply[MAX];

    signal(SIGPIPE, SIG_IGN);

    if (server_init() < 0)
    {
        return 1;
    }

    int done = 0;
    while (!done)   
    {
        socklen_t len = sizeof(client_addr);
        csock = accept(mysock, (struct sockaddr *)&client_addr, &len);
        if (csock < 0)
        {
            perror("accept");
            continue;
        }
        printf("Accepted connection from %s\n", inet_ntoa(client_addr.sin_addr));

        while (1)   
        {
            if (read_full(csock, request, MAX) <= 0)
            {
                printf("Client disconnected\n");
                break;
            }

            if (handle_request(request, reply))  
            {
                printf("Client sent exit, server shutting down\n");
                done = 1;
                break;
            }

            if (write_full(csock, reply, MAX) < 0)
            {
                break;
            }
        }
        close(csock);
    }

    close(mysock);
    return 0;
}

int server_init(void)
{
    mysock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (mysock < 0)
    {
        perror("socket");
        return -1;
    }

    int yes = 1;
    setsockopt(mysock, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);   
    server_addr.sin_port = htons(SERVER_PORT);

    if (bind(mysock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
    {
        perror("bind");
        return -1;
    }

    if (listen(mysock, 5) < 0)
    {
        perror("listen");
        return -1;
    }

    printf("Server listening on port %d\n", SERVER_PORT);
    return 0;
}

struct account *find_account(int number)
{
    for (int i = 0; i < num_accounts; i++)
    {
        if (accounts[i].number == number)
        {
            return &accounts[i];
        }
    }

    if (num_accounts == MAX_ACCOUNTS)
    {
        return NULL;
    }

    accounts[num_accounts].number = number;
    accounts[num_accounts].balance = START_BALANCE;
    return &accounts[num_accounts++];
}

void log_transaction(int number, const char *text)
{
    FILE *log = fopen(LOG_FILE, "a");
    if (log == NULL)
    {
        perror("fopen log");
        return;
    }

    time_t now = time(NULL);
    fprintf(log, "%s - Account: %d - %s\n", ctime(&now), number, text);
    fclose(log);
}

int handle_request(const char *request, char *reply)
{
    int number;
    char command[32];
    double amount = 0;
    char text[MAX];

    int fields = sscanf(request, "%d %31s %lf", &number, command, &amount);

    memset(reply, 0, MAX);

    if (fields < 2 || number <= 0)
    {
        snprintf(reply, MAX, "Invalid request");
        return 0;
    }

    if (strcmp(command, "exit") == 0)
    {
        return 1;
    }

    struct account *acct = find_account(number);
    if (acct == NULL)
    {
        snprintf(reply, MAX, "Too many accounts");
        return 0;
    }

    if (strcmp(command, "balance") == 0)
    {
        snprintf(reply, MAX, "Current balance: $%.2f", acct->balance);
    }
    else if (strcmp(command, "deposit") == 0 || strcmp(command, "withdraw") == 0)
    {
        if (fields < 3 || amount <= 0)
        {
            snprintf(reply, MAX, "Invalid amount. Use: %s <amount>", command);
            return 0;
        }

        if (strcmp(command, "deposit") == 0)
        {
            acct->balance += amount;
            snprintf(text, MAX, "Deposit of $%.2f successful. New balance: $%.2f",
                     amount, acct->balance);
        }
        else if (amount <= acct->balance)
        {
            acct->balance -= amount;
            snprintf(text, MAX, "Withdrawal of $%.2f successful. New balance: $%.2f",
                     amount, acct->balance);
        }
        else
        {
            snprintf(text, MAX, "Withdrawal of $%.2f declined, insufficient funds. Balance: $%.2f",
                     amount, acct->balance);
        }

        log_transaction(number, text);
        snprintf(reply, MAX, "%s", text);
    }
    else
    {
        snprintf(reply, MAX, "Unknown command");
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