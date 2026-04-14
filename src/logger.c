#include "logger.h"
#include <stdio.h>
#include <sys/time.h>
#include <pthread.h>

static int logging_enabled = 0;
static long long total_requests = 0;
static long long total_time_us = 0;
static pthread_mutex_t log_mutex = PTHREAD_MUTEX_INITIALIZER;

void set_logging(int enable) {
    logging_enabled = enable;
}

long long get_current_time_us() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (long long)tv.tv_sec * 1000000 + tv.tv_usec;
}

void log_request_times(long long start_us, long long end_us) {
    if (!logging_enabled) return;
    
    pthread_mutex_lock(&log_mutex);
    total_requests++;
    total_time_us += (end_us - start_us);
    pthread_mutex_unlock(&log_mutex);
}

void print_summary() {
    if (!logging_enabled) return;
    
    printf("\n--- Server Logging Summary ---\n");
    printf("Total requests handled: %lld\n", total_requests);
    if (total_requests > 0) {
        printf("Average response time : %.2f ms\n", (double)total_time_us / (total_requests * 1000.0));
    }
    printf("------------------------------\n");
}
