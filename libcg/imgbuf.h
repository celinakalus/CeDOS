#ifndef INCLUDE_IMGBUF_H
#define INCLUDE_IMGBUF_H

struct image_buffer {
    char* buffer;

    int width;
    int height;

    int x;
    int y;
};

#endif
