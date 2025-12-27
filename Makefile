CC = gcc
CFLAGS = -Wall -Wextra -Wpedantic -g -Wno-unused-parameter -fsanitize=address,undefined
OBJS = command.o token.o

mysh: $(OBJS) mysh.c command.h token.h
	$(CC) $(OBJS) $@.c $(CFLAGS) -o $@

command.o: command.c command.h
	$(CC) $(CFLAGS) -c $<
token.o: token.c token.h
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f mysh $(OBJS)
