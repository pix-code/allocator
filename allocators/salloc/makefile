all: run

run: salloc
	clear
	./salloc

main: main.c
	gcc -std=c17 -Wall -Wextra -Wpedantic -Werror salloc.c -o salloc

clean:
	rm -rf salloc

.PHONY: build clean run
