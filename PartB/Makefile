CC = gcc
CFLAGS = -Wall -Wextra

all: shell server client

shell: shell.c
	$(CC) $(CFLAGS) shell.c -o shell

server: server.c auth.c
	$(CC) $(CFLAGS) server.c auth.c -o server

client: client.c
	$(CC) $(CFLAGS) client.c -o client

clean:
	rm -f server client shell