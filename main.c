#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>
#include "image.h"
#include "worker.h"
#define WORKERS 3
// worker and child mean the same thing, I could have used CHILDREN instead

typedef struct {
    int start_row;
    int num_rows;
    int width;
    int height;
    int filter;
} header_t;

// read_all function is AI generated; the function read() might retrun less bytes than asked for, so read_all is defined to keep looping until it has everything
static void read_all(int fd, void *buf, int n){
    int total = 0;
    while (total < n){
        int r = read(fd, (char*)buf + total, n - total);
        if (r <=0) break;
        total += r;
    }
}

// write_all ensures same functionality as read_all but for writing
static void write_all(int fd, const void *buf, int n){
    int total = 0;
    while (total < n){
        int w = write(fd, (const char*)buf + total, n - total);
        if (w <= 0) {
            perror("write error");
            exit(1);
        }
        total += w;
    }
}

int main(int argc, char *argv[]){
    if (argc !=4){
        printf("Usage: %s input.ppm output.ppm <greyscale or invert>\n", argv[0]);
        return 1;
    }
    // logic to decide what filter to apply
    int filter; 
    if (strcmp(argv[3], "greyscale") == 0){
        filter = FILTER_GREYSCALE;
    } else if (strcmp(argv[3], "invert") == 0){
        filter = FILTER_INVERT;
    } else if (strcmp(argv[3], "blur") == 0){
        filter = FILTER_BLUR;
    } else if (strcmp(argv[3], "edge") == 0){
        filter = FILTER_EDGE;
    } else {
        printf("Unknown filter: %s\n", argv[3]);
        return 1;
    }

    image_t img = read_ppm(argv[1]);

    int to_worker[WORKERS][2]; 
    int from_worker[WORKERS][2];

    // 6 pipes are made, where to_worker is parent to child, and from_worker is child to parent
    for (int i=0; i<WORKERS; i++){
        if (pipe(to_worker[i]) == -1 || pipe(from_worker[i]) == -1) {
            perror("pipe failed");
            exit(1);
        }
    }

    for (int i=0; i<WORKERS; i++){
        // fork WORKERS (3) children
        pid_t pid = fork();

        if (pid < 0) {
            perror("fork failed");
            exit(1);
        } 
        //If pid == 0, we are in the child process
        else if (pid == 0) { 
            // close the unnecessary reads/writes
            for (int k = 0; k < WORKERS; k++) {
                if (k == i) {
                    close(to_worker[k][1]);
                    close(from_worker[k][0]);
                } else {
                    close(to_worker[k][0]);
                    close(to_worker[k][1]);
                    close(from_worker[k][0]);
                    close(from_worker[k][1]);
                }
            }
            worker_loop(to_worker[i][0], from_worker[i][1]); // image processing happens here!
            // might look similar to line 82, but this is in the child! the other is when we finished the fork
            close(to_worker[i][0]);
            close(from_worker[i][1]);
            exit(0);
        }
    }

    // closes the from_worker's read, as we are writing to children (workers), and closes the to_worker's write, as we are reading from children
    for (int i=0; i <WORKERS; i++){
        close(to_worker[i][0]);
        close(from_worker[i][1]);
    }

    // at this point, each child has their own chunk of the result, the parent still needs to 
    // collect the chunks from all 3 workers (from_worker pipe), reassemble the complete image, and save image using write_ppm

    int rows_per_worker = (img.height + WORKERS - 1)/WORKERS; // ceiling division
    int full_size = img.width * img.height *3; // total bytes (the amount of data sent to each worker)

    for (int i=0; i <WORKERS; i++){
        header_t h;
        h.start_row = i*rows_per_worker;
        if (i == WORKERS -1){
            h.num_rows = img.height - h.start_row;
        } else {
            h.num_rows = rows_per_worker;
        }
        h.width = img.width;
        h.height = img.height;
        h.filter = filter;

        // builds a header (compact info), for the example of 1124 rows...
        // worker 0: start_row=0, num_rows = 375
        // worker 1: start_row = 375, num_rows = 375
        // worker 2: start_row = 750, num_rows = 374 (remainder)

        write_all(to_worker[i][1], &h, sizeof(h));
        write_all(to_worker[i][1], img.data, full_size);
        close(to_worker[i][1]);

        // sends the header, and full image to each worker to_worker, before closing
    }
    for (int i = 0;i<WORKERS; i++){
        // from each worker, we read the results back
        header_t h;
        read_all(from_worker[i][0],&h,sizeof(h));
        int out_size = h.width * h.num_rows * 3;
        unsigned char *buf = malloc(out_size);
        if (!buf) {
            perror("malloc failed in main");
            exit(1);
        }
        read_all(from_worker[i][0], buf, out_size);

        // calculates exact position where worker's rows belong. this stitches the image together as you can say
        int offset = h.start_row * h.width * 3;
        for (int j=0;j<out_size;j++){
            img.data[offset+j] = buf[j];
        }
        free(buf);
        close(from_worker[i][0]);
        // finally closes from_workers
    }
    for (int i = 0; i<WORKERS; i++){
        wait(NULL);
    }
    write_ppm(argv[2], img);
    free(img.data);
    return 0;

    
}