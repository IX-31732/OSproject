#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PROC 10

typedef struct {
    char name[10];
    int arrival_time;
    int burst_time;
    int priority;
    int remaining_time;
    int start_time;
    int finish_time;
    int waiting_time;
    int turnaround_time;
    int is_completed;
} Process;

Process procs[MAX_PROC];
int n_procs;

//初始化测试进程数据
void init_test_processes() {
    printf("Enter number of processes (1-%d): ", MAX_PROC);
    scanf("%d", &n_procs);
    if (n_procs < 1) n_procs = 1;
    if (n_procs > MAX_PROC) n_procs = MAX_PROC;
    for (int i = 0; i < n_procs; i++) {
        printf("Process %d name: ", i + 1);
        scanf("%9s", procs[i].name);
        printf("Process %d arrival time: ", i + 1);
        scanf("%d", &procs[i].arrival_time);
        printf("Process %d burst time: ", i + 1);
        scanf("%d", &procs[i].burst_time);
        printf("Process %d priority: ", i + 1);
        scanf("%d", &procs[i].priority);
        printf("\n");
    }
}

void reset_procs_state() {
    for (int i = 0; i < n_procs; i++) {
        procs[i].remaining_time = procs[i].burst_time;
        procs[i].is_completed = 0;
        procs[i].start_time = 0;
        procs[i].finish_time = 0;
        procs[i].waiting_time = 0;
        procs[i].turnaround_time = 0;
    }
}

void calculate_and_print_metrics() {
    float total_turnaround = 0, total_waiting = 0;
    printf("\n%-10s %-10s %-10s %-10s %-10s\n", "Name", "Start", "Finish", "TAT", "WT");
    for (int i = 0; i < n_procs; i++) {
        procs[i].turnaround_time = procs[i].finish_time - procs[i].arrival_time;
        procs[i].waiting_time = procs[i].turnaround_time - procs[i].burst_time;
        total_turnaround += procs[i].turnaround_time;
        total_waiting += procs[i].waiting_time;
        printf("%-10s %-10d %-10d %-10d %-10d\n", procs[i].name, procs[i].start_time, procs[i].finish_time, procs[i].turnaround_time, procs[i].waiting_time);
    }
    printf("Average Turnaround Time: %.2f\n", total_turnaround / n_procs);
    printf("Average Waiting Time: %.2f\n", total_waiting / n_procs);
}

void fcfs_sched() {
    printf("\nFirst-Come-First-Serve\n");
    for (int i = 0; i < n_procs - 1; i++) {
        for (int j = 0; j < n_procs - i - 1; j++) {
            if (procs[j].arrival_time > procs[j + 1].arrival_time) {
                Process temp = procs[j];
                procs[j] = procs[j + 1];
                procs[j + 1] = temp;
            }
        }
    }
    int current_time = 0;
    for (int i = 0; i < n_procs; i++) {
        if (current_time < procs[i].arrival_time) current_time = procs[i].arrival_time;
        procs[i].start_time = current_time;
        current_time += procs[i].burst_time;
        procs[i].finish_time = current_time;
    }
    calculate_and_print_metrics();
}

void sjf_sched() {
    printf("\nShortest Job First (SJF, Non-preemptive)\n");
    int completed = 0, current_time = 0;
    int visited[MAX_PROC] = {0};
    while (completed != n_procs) {
        int idx = -1;
        int min_burst = 9999;
        for (int i = 0; i < n_procs; i++) {
            if (procs[i].arrival_time <= current_time && !visited[i]) {
                if (procs[i].burst_time < min_burst) {
                    min_burst = procs[i].burst_time;
                    idx = i;
                } else if (procs[i].burst_time == min_burst && procs[i].arrival_time < procs[idx].arrival_time) {
                    idx = i;
                }
            }
        }
        if (idx != -1) {
            procs[idx].start_time = current_time;
            current_time += procs[idx].burst_time;
            procs[idx].finish_time = current_time;
            visited[idx] = 1;
            completed++;
        } else {
            current_time++;
        }
    }
    calculate_and_print_metrics();
}

void rr_sched() {
    printf("\nRound Robin (RR, Time Slice=2)\n");
    int time_slice = 2;
    int current_time = 0, completed = 0;
    int queue[MAX_PROC * 10];
    int front = 0, rear = 0;
    int visited[MAX_PROC] = {0};
    for(int i=0; i<n_procs; i++) {
        if(procs[i].arrival_time == 0) {
            queue[rear++] = i;
            visited[i] = 1;
        }
    }
    while (completed != n_procs) {
        if (front == rear) {
             current_time++;
             for(int i=0; i<n_procs; i++) {
                 if(procs[i].arrival_time == current_time && !visited[i]) {
                     queue[rear++] = i;
                     visited[i] = 1;
                 }
             }
             continue;
        }
        int idx = queue[front++];
        if (procs[idx].remaining_time > 0) {
            if(procs[idx].remaining_time == procs[idx].burst_time) 
                procs[idx].start_time = current_time;
            int exec_time = (procs[idx].remaining_time < time_slice) ? procs[idx].remaining_time : time_slice;
            current_time += exec_time;
            procs[idx].remaining_time -= exec_time;
            for(int i=0; i<n_procs; i++) {
                if(procs[i].arrival_time <= current_time && !visited[i]) {
                     queue[rear++] = i;
                     visited[i] = 1;
                }
            }
            if (procs[idx].remaining_time > 0) {
                queue[rear++] = idx;
            } else {
                procs[idx].finish_time = current_time;
                completed++;
            }
        }
    }
    calculate_and_print_metrics();
}

void priority_sched() {
    printf("\nPriority Scheduling\n");
    int completed = 0, current_time = 0;
    int visited[MAX_PROC] = {0};
    while (completed != n_procs) {
        int idx = -1;
        int highest_priority = 9999;
        for (int i = 0; i < n_procs; i++) {
            if (procs[i].arrival_time <= current_time && !visited[i]) {
                if (procs[i].priority < highest_priority) {
                    highest_priority = procs[i].priority;
                    idx = i;
                }
            }
        }
        if (idx != -1) {
            procs[idx].start_time = current_time;
            current_time += procs[idx].burst_time;
            procs[idx].finish_time = current_time;
            visited[idx] = 1;
            completed++;
        } else {
            current_time++;
        }
    }
    calculate_and_print_metrics();
}

int main() {
    printf("Operating System Course Design Demo - Module 1\n");
    printf("[Module 1] Processor Scheduling Simulation\n");
    printf("Please input the process count and parameters below:\n");
    printf("  For each process, enter: name arrival_time burst_time priority\n");
    printf("  Name max length is 9 characters.\n\n");
    init_test_processes();
    reset_procs_state();
    fcfs_sched();
    reset_procs_state();
    sjf_sched();
    reset_procs_state();
    rr_sched();
    reset_procs_state();
    priority_sched();
    printf("Module 1 Demonstration Completed\n");
    return 0;
}