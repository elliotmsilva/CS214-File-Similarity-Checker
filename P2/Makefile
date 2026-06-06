CC = gcc
CFLAGS = -g -Wall -Werror -fsanitize=address,undefined

all: compare lowercase wfd

compare: compare.c
	$(CC) $(CFLAGS) -o compare compare.c -lm

lowercase: lowercase.c
	$(CC) $(CFLAGS) -o lowercase lowercase.c -lm

wfd: wfd.c
	$(CC) $(CFLAGS) -o wfd wfd.c -lm

debug: compare.c
	$(CC) $(CFLAGS) -o compare compare.c -lm -DDEBUG=1

clean:
	rm -f *.o compare lowercase wfd