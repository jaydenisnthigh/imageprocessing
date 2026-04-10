#ifndef IMAGE_H
#define IMAGE_H

typedef struct {
    int width;
    int height;
    unsigned char *data;
} image_t;

image_t read_ppm(const char *filename);
void write_ppm(const char *filename, image_t img);

#endif