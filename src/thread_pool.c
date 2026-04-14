#include "thread_pool.h"
#include "request_handler.h"
#include "logger.h"
#include "profiler.h"
#include <pthread.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>

#define MAX_QUEUE 10000

static int client_queue[MAX_QUEUE];
static int queue_front = 0;
static int queue_rear = 0;
static int queue_count = 0;

static pthread_mutex_t queue_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t queue_cond = PTHREAD_COND_INITIALIZER;

static pthread_t *threads = NULL;
static int thread_count = 0;
static int stop = 0;

static void* worker_thread(void* arg) {
    while (1) {
        pthread_mutex_lock(&queue_mutex);
        
        while (queue_count == 0 && !stop) {
            pthread_cond_wait(&queue_cond, &queue_mutex);
        }
        
        if (stop && queue_count == 0) {
            pthread_mutex_unlock(&queue_mutex);
            break;
        }
        
        int client_fd = client_queue[queue_front];
        queue_front = (queue_front + 1) % MAX_QUEUE;
        queue_count--;
        
        pthread_mutex_unlock(&queue_mutex);
        
        start_timer("thread_worker");
        long long t_start = get_current_time_us();
        
        handle_request(client_fd);
        
        long long t_end = get_current_time_us();
        log_request_times(t_start, t_end);
        end_timer("thread_worker");
    }
    return NULL;
}

void init_thread_pool(int num_threads) {
    thread_count = num_threads;
    threads = malloc(sizeof(pthread_t) * num_threads);
    for (int i = 0; i < num_threads; i++) {
        pthread_create(&threads[i], NULL, worker_thread, NULL);
    }
}

void enqueue_request(int client_fd) {
    pthread_mutex_lock(&queue_mutex);
    if (queue_count < MAX_QUEUE) {
        client_queue[queue_rear] = client_fd;
        queue_rear = (queue_rear + 1) % MAX_QUEUE;
        queue_count++;
        pthread_cond_signal(&queue_cond);
    } else {
        close(client_fd);
    }
    pthread_mutex_unlock(&queue_mutex);
}

void destroy_thread_pool() {
    pthread_mutex_lock(&queue_mutex);
    stop = 1;
    pthread_cond_broadcast(&queue_cond);
    pthread_mutex_unlock(&queue_mutex);
    
    for (int i = 0; i < thread_count; i++) {
        pthread_join(threads[i], NULL);
    }
    free(threads);
}
