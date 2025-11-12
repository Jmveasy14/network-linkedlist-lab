serv: serv.c list.c 
	gcc serv.c list.c -lpthread -Wformat -Wall -o server
cli: cli.c 
	gcc cli.c -Wformat -Wall -o client

.PHONY: all clean

all: serv cli

clean:
	rm -f server client