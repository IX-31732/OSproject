#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MEM_SIZE 100
#define BLOCK_SIZE 100
#define DISK_SIZE 1000

typedef struct {
    int start;
    int size;
    int is_free;
    int pid;
} Partition;

Partition partitions[20];
int part_count = 0;
void init_memory() {
    partitions[0].start = 0;
    partitions[0].size = MEM_SIZE;
    partitions[0].is_free = 1;
    partitions[0].pid = -1;
    part_count = 1;
}
void first_fit_alloc(int pid, int size) {
    for (int i = 0; i < part_count; i++) {
        if (partitions[i].is_free && partitions[i].size >= size) {
            if (partitions[i].size > size) {
                for (int k = part_count; k > i; k--) {
                    partitions[k] = partitions[k - 1];
                }
                part_count++;
                partitions[i + 1].start = partitions[i].start + size;
                partitions[i + 1].size = partitions[i].size - size;
                partitions[i + 1].is_free = 1;
                partitions[i + 1].pid = -1;
            }
            partitions[i].size = size;
            partitions[i].is_free = 0;
            partitions[i].pid = pid;
            printf("Process %d allocated successfully, Start: %d, Size: %d\n", pid, partitions[i].start, size);
            return;
        }
    }
    printf("Process %d allocation failed: Insufficient memory\n", pid);
}

void display_memory() {
    printf("\nMemory Partition Status\n");
    printf("%-10s %-10s %-10s %-10s\n", "Start", "Size", "Status", "PID");
    for (int i = 0; i < part_count; i++) {
        printf("%-10d %-10d %-10s %-10d\n", 
               partitions[i].start, 
               partitions[i].size, 
               partitions[i].is_free ? "Free" : "Occupied",
               partitions[i].pid);
    }
}

void fifo_page_replacement(int pages[], int len) {
    #define FRAME_COUNT 3
    int frames[FRAME_COUNT];
    int page_faults = 0;
    int index = 0;
    printf("\nFIFO Page Replacement\n");
    for (int i = 0; i < FRAME_COUNT; i++) frames[i] = -1;
    for (int i = 0; i < len; i++) {
        int page = pages[i];
        int found = 0;
        for (int j = 0; j < FRAME_COUNT; j++) {
            if (frames[j] == page) { found = 1; break; }
        }
        if (!found) {
            page_faults++;
            frames[index] = page;
            index = (index + 1) % FRAME_COUNT;
        }    
        printf("Page %d: [ ", page);
        for(int k=0; k<FRAME_COUNT; k++) printf("%d ", frames[k]);
        printf("] %s\n", found ? "Hit" : "Fault");
    }
    printf("Page Faults: %d, Page Fault Rate: %.2f%%\n", page_faults, (float)page_faults/len*100);
}

void lru_page_replacement(int pages[], int len) {
    #define FRAME_COUNT 3
    int frames[FRAME_COUNT];
    int last_used[FRAME_COUNT];
    int page_faults = 0;
    int time = 0;
    printf("\nLRU Page Replacement\n");
    for (int i = 0; i < FRAME_COUNT; i++) { frames[i] = -1; last_used[i] = -1; }
    for (int i = 0; i < len; i++) {
        int page = pages[i];
        time++;
        int found = -1;     
        for (int j = 0; j < FRAME_COUNT; j++) {
            if (frames[j] == page) { found = j; break; }
        }
        if (found != -1) {
            last_used[found] = time;
        } else {
            page_faults++;
            int lru_idx = 0;
            int min_time = last_used[0];
            int empty_found = 0;         
            for(int k=0; k<FRAME_COUNT; k++){
                if(frames[k] == -1) { lru_idx = k; empty_found = 1; break; }
            }
            if(!empty_found) {
                for (int j = 1; j < FRAME_COUNT; j++) {
                    if (last_used[j] < min_time) { min_time = last_used[j]; lru_idx = j; }
                }
            }        
            frames[lru_idx] = page;
            last_used[lru_idx] = time;
        }
        printf("Page %d: [ ", page);
        for(int k=0; k<FRAME_COUNT; k++) printf("%d ", frames[k]);
        printf("] %s\n", found != -1 ? "Hit" : "Fault");
    }
    printf("Page Faults: %d, Page Fault Rate: %.2f%%\n", page_faults, (float)page_faults/len*100);
}

void best_fit_alloc(int pid, int size) {
    int best_idx = -1;
    int best_size = 999999;
    for (int i = 0; i < part_count; i++) {
        if (partitions[i].is_free && partitions[i].size >= size) {
            if (partitions[i].size < best_size) {
                best_size = partitions[i].size;
                best_idx = i;
            }
        }
    }
    if (best_idx == -1) {
        printf("Process %d allocation failed: Insufficient memory\n", pid);
        return;
    }

    if (partitions[best_idx].size > size) {
        for (int k = part_count; k > best_idx; k--) {
            partitions[k] = partitions[k - 1];
        }
        part_count++;
        partitions[best_idx + 1].start = partitions[best_idx].start + size;
        partitions[best_idx + 1].size = partitions[best_idx].size - size;
        partitions[best_idx + 1].is_free = 1;
        partitions[best_idx + 1].pid = -1;
    }
    partitions[best_idx].size = size;
    partitions[best_idx].is_free = 0;
    partitions[best_idx].pid = pid;
    printf("Process %d (Best-Fit) allocated successfully, Start: %d, Size: %d\n", pid, partitions[best_idx].start, size);
}

int main() {
    printf("Operating System Course Design Demo - Module 2\n");
    printf("[Module 2] Memory Management Simulation\n");
    init_memory();
    printf("\nFirst-Fit Algorithm\n");
    first_fit_alloc(1, 20);
    first_fit_alloc(2, 30);
    first_fit_alloc(3, 25);
    display_memory();
    printf("\nBest-Fit Algorithm\n");
    best_fit_alloc(4, 15);
    best_fit_alloc(5, 10);
    display_memory();
    printf("\nPage Replacement Algorithm Demo\n");
    int pages[] = {7, 0, 1, 2, 0, 3, 0, 4, 2, 3};
    int len = sizeof(pages)/sizeof(pages[0]);
    fifo_page_replacement(pages, len);
    lru_page_replacement(pages, len);
    printf("Module 2 Demonstration Completed\n");
    return 0;
}