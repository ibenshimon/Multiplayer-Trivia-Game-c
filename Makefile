all: server client

server: server.c
	gcc -Wall -Werror -pedantic -o server server.c

client: client.c
	gcc -Wall -Werror -pedantic -o client client.c

clean:
	rm -f server client