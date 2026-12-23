#ifndef FS_H
#define FS_H

#define MAX_INODES 2
#define MAX_BLOCKS 2
#define BLOCK_SIZE 64
#define MAX_FILENAME 32
#define MAX_OPEN_FILES 4
#define T_DIR 1
#define T_FILE 2
#define O_RDONLY 0

struct inode {
    int type;
    int file_size;
    int block_id;
};

struct directory_entry {
    char filename[MAX_FILENAME];
    int inode_id;
};

struct open_file {
    int used;
    int inode_id;
    int offset;
    int flags;
};

struct filesystem {
    struct inode inodes[MAX_INODES];
    struct directory_entry dir_entries[MAX_INODES];
    char blocks[MAX_BLOCKS][BLOCK_SIZE];
    struct open_file open_files[MAX_OPEN_FILES];
};

void fs_init(struct filesystem *fs);
int fs_open(struct filesystem *fs,
            const char *filename,
            int flags);

#endif