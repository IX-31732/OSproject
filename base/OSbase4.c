#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BLOCK_SIZE 100
#define DISK_SIZE 1000
#define MAX_FILES 10

typedef struct {
    char filename[20];
    int size;
    int block_index;
    int is_used;
} FileNode;

FileNode file_table[MAX_FILES];
char disk[DISK_SIZE];
int free_block_map[DISK_SIZE / BLOCK_SIZE];

void init_fs() {
    memset(file_table, 0, sizeof(file_table));
    memset(disk, 0, sizeof(disk));
    memset(free_block_map, 0, sizeof(free_block_map));
    printf("File system initialized.\n");
}

void create_file(char *name, char *content) {
    int file_idx = -1;
    for (int i = 0; i < MAX_FILES; i++) {
        if (!file_table[i].is_used) { file_idx = i; break; }
    }
    if (file_idx == -1) { printf("Error: File table is full.\n"); return; }
    int block_idx = -1;
    int total_blocks = DISK_SIZE / BLOCK_SIZE;
    for (int i = 0; i < total_blocks; i++) {
        if (free_block_map[i] == 0) { block_idx = i; break; }
    }
    if (block_idx == -1) { printf("Error: Disk space insufficient.\n"); return; }
    int len = strlen(content);
    if (len > BLOCK_SIZE) len = BLOCK_SIZE;
    memcpy(disk + block_idx * BLOCK_SIZE, content, len);
    strcpy(file_table[file_idx].filename, name);
    file_table[file_idx].size = len;
    file_table[file_idx].block_index = block_idx;
    file_table[file_idx].is_used = 1;
    free_block_map[block_idx] = 1;
    printf("File '%s' created successfully, Size: %d bytes.\n", name, len);
}

void read_file(char *name) {
    for (int i = 0; i < MAX_FILES; i++) {
        if (file_table[i].is_used && strcmp(file_table[i].filename, name) == 0) {
            printf("Reading file '%s': \n", name);
            char buf[BLOCK_SIZE + 1];
            memcpy(buf, disk + file_table[i].block_index * BLOCK_SIZE, file_table[i].size);
            buf[file_table[i].size] = '\0';
            printf("%s\n", buf);
            return;
        }
    }
    printf("Error: File '%s' does not exist.\n", name);
}

void delete_file(char *name) {
    for (int i = 0; i < MAX_FILES; i++) {
        if (file_table[i].is_used && strcmp(file_table[i].filename, name) == 0) {
            free_block_map[file_table[i].block_index] = 0;
            file_table[i].is_used = 0;
            file_table[i].size = 0;
            memset(file_table[i].filename, 0, 20);
            printf("File '%s' deleted.\n", name);
            return;
        }
    }
    printf("Error: File '%s' does not exist.\n", name);
}

void list_files() {
    printf("\nFile List\n");
    printf("%-20s %-10s %-10s\n", "Name", "Size", "BlockIdx");
    for (int i = 0; i < MAX_FILES; i++) {
        if (file_table[i].is_used) {
            printf("%-20s %-10d %-10d\n", file_table[i].filename, file_table[i].size, file_table[i].block_index);
        }
    }
}

int main() {
    printf("Operating System Course Design Demo - Module 4\n");
    printf("[Module 4] File System Simulation\n");
    init_fs();
    create_file("test1.txt", "Hello World");
    create_file("test2.txt", "Operating System");
    create_file("test3.txt", "Course Design");
    list_files();
    printf("\n");
    read_file("test1.txt");
    read_file("test2.txt");
    delete_file("test2.txt");
    list_files();
    printf("Module 4 Demonstration Completed\n");
    return 0;
}