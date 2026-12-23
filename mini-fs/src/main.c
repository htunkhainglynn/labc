#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "fs.h"

int main(void) {
    struct filesystem fs;

    fs_init(&fs);

    assert(fs.inodes[0].type == T_DIR);

    assert(fs.inodes[1].type == T_FILE);
    assert(fs.inodes[1].file_size == 9);
    assert(fs.inodes[1].block_id == 1);

    assert(fs.dir_entries[0].inode_id == 1);
    assert(strcmp(fs.dir_entries[0].filename,
                  "apple.dat") == 0);

    assert(strcmp(fs.blocks[1], "apple 100") == 0);

    puts("[PASS] fs_init");

    return 0;
}