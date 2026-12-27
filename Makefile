CC = gcc
CFLAGS = -Wall -pthread
FILES = main.c kernel.c memory.c mmu.c loader.c

main: $(FILES)
	$(CC) $(CFLAGS) $(FILES) -o main
clean:
	rm -f main