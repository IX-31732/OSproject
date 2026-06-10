#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
    #include <windows.h>
    #include <process.h>
    //Windows下的信号量实现
    typedef struct {
        HANDLE sem;
    } sem_t;
    
    static inline int win_sem_init(sem_t *sem, int pshared, unsigned int value) {
        sem->sem = CreateSemaphore(NULL, value, 9999, NULL);
        return sem->sem ? 0 : -1;
    }
    
    static inline int win_sem_wait(sem_t *sem) {
        return WaitForSingleObject(sem->sem, INFINITE) == WAIT_OBJECT_0 ? 0 : -1;
    }
    
    static inline int win_sem_post(sem_t *sem) {
        return ReleaseSemaphore(sem->sem, 1, NULL) ? 0 : -1;
    }
    
    static inline int win_sem_destroy(sem_t *sem) {
        return CloseHandle(sem->sem) ? 0 : -1;
    }
    
    #define sem_init(s, p, v) win_sem_init(s, p, v)
    #define sem_wait(s) win_sem_wait(s)
    #define sem_post(s) win_sem_post(s)
    #define sem_destroy(s) win_sem_destroy(s)
    
    //Windows下的pthread互斥锁实现
    typedef CRITICAL_SECTION pthread_mutex_t;
    
    static inline int win_mutex_init(pthread_mutex_t *mutex, void *attr) {
        InitializeCriticalSection(mutex);
        return 0;
    }
    
    static inline int win_mutex_lock(pthread_mutex_t *mutex) {
        EnterCriticalSection(mutex);
        return 0;
    }
    
    static inline int win_mutex_unlock(pthread_mutex_t *mutex) {
        LeaveCriticalSection(mutex);
        return 0;
    }
    
    static inline int win_mutex_destroy(pthread_mutex_t *mutex) {
        DeleteCriticalSection(mutex);
        return 0;
    }
    
    #define pthread_mutex_init(m, a) win_mutex_init(m, a)
    #define pthread_mutex_lock(m) win_mutex_lock(m)
    #define pthread_mutex_unlock(m) win_mutex_unlock(m)
    #define pthread_mutex_destroy(m) win_mutex_destroy(m)
    
    //Windows下的pthread线程实现
    typedef HANDLE pthread_t;
    #define pthread_create(thread, attr, func, arg) \
        ((*(thread) = (HANDLE)_beginthreadex(NULL, 0, (unsigned(__stdcall*)(void*))(func), arg, 0, NULL)) != NULL ? 0 : -1)
    
    static inline int win_pthread_join(pthread_t thread, void **retval) {
        WaitForSingleObject(thread, INFINITE);
        CloseHandle(thread);
        return 0;
    }
    
    #define pthread_join(t, r) win_pthread_join(t, r)
    
    //usleep实现
    #define usleep(usec) Sleep((usec) / 1000)
#else
    #include <unistd.h>
    #include <pthread.h>
    #include <semaphore.h>
#endif

#define BUFFER_SIZE 5
#define NUM_ITEMS 5
#define N_PHIL 5

// 生产者-消费者变量
int pc_buffer[BUFFER_SIZE];
int pc_in = 0;
int pc_out = 0;
sem_t sem_empty;
sem_t sem_full;
pthread_mutex_t pc_mutex;

// 读者-写者变量
int rw_shared = 0;
int rw_read_count = 0;
sem_t rw_mutex; // protect read count
sem_t rw_wrt;   // allow writers exclusive access

// 哲学家就餐
pthread_mutex_t forks[N_PHIL];

// 线程函数前置声明
void *reader_thread(void *arg);
void *writer_thread(void *arg);
void *philosopher(void *arg);

void *producer(void *arg) {
    int id = *(int *)arg;
    for (int i = 0; i < NUM_ITEMS; i++) {
        int item = rand() % 100;
        sem_wait(&sem_empty);
        pthread_mutex_lock(&pc_mutex);
        pc_buffer[pc_in] = item;
        printf("[Producer %d] Produced: %d at Index %d\n", id, item, pc_in);
        pc_in = (pc_in + 1) % BUFFER_SIZE;
        pthread_mutex_unlock(&pc_mutex);
        sem_post(&sem_full);
        usleep(100000);
    }
    return NULL;
}

void *consumer(void *arg) {
    int id = *(int *)arg;
    for (int i = 0; i < NUM_ITEMS; i++) {
        sem_wait(&sem_full);
        pthread_mutex_lock(&pc_mutex);
        int item = pc_buffer[pc_out];
        printf("[Consumer %d] Consumed: %d from Index %d\n", id, item, pc_out);
        pc_buffer[pc_out] = -1;
        pc_out = (pc_out + 1) % BUFFER_SIZE;
        pthread_mutex_unlock(&pc_mutex);
        sem_post(&sem_empty);
        usleep(150000);
    }
    return NULL;
}

void run_producer_consumer() {
    printf("\nProducer-Consumer Problem Simulation\n");
    pthread_t prod_threads[2], cons_threads[2];
    int prod_ids[] = {1, 2};
    int cons_ids[] = {1, 2};
    //初始化信号量和互斥锁
    if (sem_init(&sem_empty, 0, BUFFER_SIZE) != 0 || 
        sem_init(&sem_full, 0, 0) != 0 ||
        pthread_mutex_init(&pc_mutex, NULL) != 0) {
        printf("Synchronization primitive initialization failed\n");
        return;
    }
    //创建线程
    for (int i = 0; i < 2; i++) {
        if (pthread_create(&prod_threads[i], NULL, producer, &prod_ids[i]) != 0) {
            printf("Failed to create producer thread\n");
        }
        if (pthread_create(&cons_threads[i], NULL, consumer, &cons_ids[i]) != 0) {
            printf("Failed to create consumer thread\n");
        }
    }
    //等待线程结束
    for (int i = 0; i < 2; i++) {
        pthread_join(prod_threads[i], NULL);
        pthread_join(cons_threads[i], NULL);
    }
    //销毁同步原语
    sem_destroy(&sem_empty);
    sem_destroy(&sem_full);
    pthread_mutex_destroy(&pc_mutex);
    printf("Simulation ended.\n");
}

//读者-写者实现
void *reader_thread(void *arg) {
    int id = *(int *)arg;
    //每个读者读两次
    for (int i = 0; i < 2; i++) {
        sem_wait(&rw_mutex);
        rw_read_count++;
        if (rw_read_count == 1) sem_wait(&rw_wrt);
        sem_post(&rw_mutex);
        //读操作
        printf("[Reader %d] Reading shared value: %d\n", id, rw_shared);
        usleep(100000);
        sem_wait(&rw_mutex);
        rw_read_count--;
        if (rw_read_count == 0) sem_post(&rw_wrt);
        sem_post(&rw_mutex);
    }
    return NULL;
}

void *writer_thread(void *arg) {
    int id = *(int *)arg;
    for (int i = 0; i < 2; i++) {
        sem_wait(&rw_wrt);
        rw_shared += id; //简单写操作
        printf("[Writer %d] Writing shared value -> %d\n", id, rw_shared);
        usleep(150000);
        sem_post(&rw_wrt);
    }
    return NULL;
}

void run_reader_writer() {
    printf("\nReader-Writer Problem Simulation\n");
    pthread_t rthreads[3], wthreads[2];
    int rids[] = {1,2,3};
    int wids[] = {1,2};
    sem_init(&rw_mutex, 0, 1);
    sem_init(&rw_wrt, 0, 1);
    for (int i = 0; i < 3; i++) pthread_create(&rthreads[i], NULL, reader_thread, &rids[i]);
    for (int i = 0; i < 2; i++) pthread_create(&wthreads[i], NULL, writer_thread, &wids[i]);
    for (int i = 0; i < 3; i++) pthread_join(rthreads[i], NULL);
    for (int i = 0; i < 2; i++) pthread_join(wthreads[i], NULL);
    sem_destroy(&rw_mutex);
    sem_destroy(&rw_wrt);
    printf("Reader-Writer simulation ended.\n");
}

//哲学家就餐实现
void *philosopher(void *arg) {
    int id = *(int *)arg;
    int left = id;
    int right = (id + 1) % N_PHIL;
    //为避免死锁，奇数号哲学家先拿右叉
    for (int i = 0; i < 3; i++) {
        printf("Philosopher %d is thinking...\n", id);
        usleep(100000);
        if (id % 2 == 0) {
            pthread_mutex_lock(&forks[left]);
            pthread_mutex_lock(&forks[right]);
        } else {
            pthread_mutex_lock(&forks[right]);
            pthread_mutex_lock(&forks[left]);
        }
        printf("Philosopher %d is eating...\n", id);
        usleep(150000);
        pthread_mutex_unlock(&forks[left]);
        pthread_mutex_unlock(&forks[right]);
    }
    return NULL;
}

void run_philosopher() {
    printf("\nDining Philosophers Simulation\n");
    pthread_t phils[N_PHIL];
    int ids[N_PHIL];
    for (int i = 0; i < N_PHIL; i++) {
        pthread_mutex_init(&forks[i], NULL);
        ids[i] = i;
    }
    for (int i = 0; i < N_PHIL; i++) pthread_create(&phils[i], NULL, philosopher, &ids[i]);
    for (int i = 0; i < N_PHIL; i++) pthread_join(phils[i], NULL);
    for (int i = 0; i < N_PHIL; i++) pthread_mutex_destroy(&forks[i]);
    printf("Dining Philosophers simulation ended.\n");
}

int main() {
    srand(time(NULL));
    printf("Operating System Course Design Demo - Module 3\n");
    printf("[Module 3] Process Synchronization Simulation\n");
    run_producer_consumer();
    run_reader_writer();
    run_philosopher();
    printf("Module 3 Demonstration Completed\n");
    return 0;
}