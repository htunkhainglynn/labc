#include "fs.h"
#include <string.h>

void fs_init(struct filesystem *fs) {
    memset(fs, 0, sizeof(*fs));

    // 1. Initialize directory inode
    fs->inodes[0].type = T_DIR;
    fs->inodes[0].file_size = 0;
    fs->inodes[0].block_id = 0;

    // 2. Initialize regular file inode
    fs->inodes[1].type = T_FILE;
    fs->inodes[1].block_id = 1;

    // 3. Initialize directory entry
    strcpy(fs->dir_entries[0].filename, "apple.dat");
    fs->dir_entries[0].inode_id = 1;

    // 4. Initialize file content
    strcpy(fs->blocks[1], "apple 100");
    fs->inodes[1].file_size = strlen(fs->blocks[1]);
}

int fs_open(struct filesystem *fs,
            const char *filename,
            int flags) {

    int inode_id = -1;

    // 1. Resolve filename to inode ID
    for (int i = 0; i < MAX_INODES; i++) {
        if (fs->dir_entries[i].filename[0] != '\0' && 
            strcmp(fs->dir_entries[i].filename, filename) == 0) {
            inode_id = fs->dir_entries[i].inode_id;
        }
    }

    // 2. Validate inode
    if (inode_id < 0 || inode_id > MAX_INODES) {
        return -1;
    }

    if (fs->inodes[inode_id].type != T_FILE) {
        return -1;
    }

    // 3. Find an available file descriptor
    for (int fd = 3; fd < MAX_OPEN_FILES; fd++) { // fd 0, 1 are os reserved for stdout and stderr
        if (!fs->open_files[fd].used) {
            fs->open_files[fd].inode_id = inode_id;
            fs->open_files[fd].offset = 0;
            fs->open_files[fd].flags = flags;
            fs->open_files[fd].used = 1;
            return fd;
        }
    }

    return -1;
}

int inode_id = -1;

    // 1. Resolve filename to inode ID
    for (int i = 0; i < MAX_INODES; i++) {
        if (fs->dir_entries[i].filename[0] != '\0' &&
            strcmp(fs->dir_entries[i].filename, filename) == 0) {
            inode_id = fs->dir_entries[i].inode_id;
            break;
        }
    }

    // 2. Validate inode
    if (inode_id < 0 || inode_id >= MAX_INODES) {
        return -1;
    }

    if (fs->inodes[inode_id].type != T_FILE) {
        return -1;
    }

    // 3. Find an available file descriptor
    for (int fd = 3; fd < MAX_OPEN_FILES; fd++) { // FD has limit. Check df -i.
        if (!fs->open_files[fd].used) {

            // 4. Initialize open file state
            fs->open_files[fd].used = 1;
            fs->open_files[fd].inode_id = inode_id;
            fs->open_files[fd].offset = 0;
            fs->open_files[fd].flags = flags;

            return fd;
        }
    }

    // No available file descriptor
    return -1;