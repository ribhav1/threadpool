all:
	gcc -o threadpool main.c threadpool.c queue.c
test: all
	./threadpool