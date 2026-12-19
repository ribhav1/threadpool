all:
	gcc -o threadpool ../queue/queue.c ../threadpool/threadpool.c benchmark.c main.c 
test: all
	./threadpool results.txt