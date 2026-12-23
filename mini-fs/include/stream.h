#ifndef STREAM_H
#define STREAM_H

#include "fs.h"

#define STREAM_BUFFER_SIZE 64

struct fs_stream {
    struct filesystem *fs;
    int fd;
    int used;
    char buffer[STREAM_BUFFER_SIZE];
    int pending_bytes;
};

struct fs_stream *fs_fopen(struct filesystem *fs,
                          const char *filename,
                          const char *mode);

int fs_fread(struct fs_stream *stream,
             char *buffer, int length);

int fs_fprintf(struct fs_stream *stream,
               const char *data);

int fs_fileno(struct fs_stream *stream);

int fs_fflush(struct fs_stream *stream);

int fs_fclose(struct fs_stream *stream);

#endif