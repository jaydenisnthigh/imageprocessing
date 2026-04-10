#include <stdio.h>
#include <stdlib.h>
#include "image.h"

image_t read_ppm(const char *filename){
    FILE *fp = fopen(filename, "rb");
    if (!fp) {
        perror("fopen");
        exit(1);
    }

    char format[3];
    int width, height, maxval;
    
    fscanf(fp, "%2s", format);
    fscanf(fp, "%d %d", &width, &height);
    fscanf(fp, "%d", &maxval);
    fgetc(fp);

    // malloc allocates width * height * 3 because each pixel needs 3 bytes (RGB), there are width*height items, each with value 3
    unsigned char *data = malloc(width * height * 3);
    if (!data) {
        perror("malloc failed in read_ppm");
        exit(1);
    }
    fread(data,3,width*height,fp); // stores raw bytes, stops when it has processed width * height items
    fclose(fp);

    image_t img = {width, height, data};
    return img;
}

void write_ppm(const char *filename, image_t img){
    FILE *fp = fopen(filename, "wb");
    if (!fp){
        perror("fopen");
        exit(1);
    }
    fprintf(fp, "P6\n%d %d\n255\n", img.width, img.height);
    // writes the data (raw bytes), which is the actual pixels of the image in binary text
    // stops when it has processed width * height items
    fwrite(img.data,3,img.width*img.height,fp);
    fclose(fp);
}