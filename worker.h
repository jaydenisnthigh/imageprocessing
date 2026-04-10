#ifndef WORKER_H
#define WORKER_H

#define FILTER_GREYSCALE 0
#define FILTER_INVERT 1
#define FILTER_BLUR 2
#define FILTER_EDGE 3

void worker_loop(int read_fd, int write_fd);

#endif