CC=gcc
CFLAGS=-Wall -g

all: Client Server

Client: Client.c
	$(CC) $(CFLAGS) Client.c -o Client

Server: Server.c
	$(CC) $(CFLAGS) Server.c -o Server

clean:
	rm -f Client Server *.o *.d