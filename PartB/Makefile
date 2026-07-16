CC = gcc
CFLAGS = -Wall -Wextra

all: shell server client

shell: shell.c
	$(CC) $(CFLAGS) shell.c -o shell

server: server.c auth.c protocol.c
	$(CC) $(CFLAGS) server.c auth.c protocol.c -o server

client: client.c protocol.c
	$(CC) $(CFLAGS) client.c protocol.c -o client

clean:
	rm -f server client shell