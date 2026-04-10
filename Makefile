all: imgproc

imgproc: main.o image.o worker.o
	gcc -Wall -Wextra main.o image.o worker.o -o imgproc

main.o: main.c
	gcc -c main.c

image.o: image.c
	gcc -c image.c

worker.o: worker.c
	gcc -c worker.c
	
clean:
	rm -f *.o imgproc