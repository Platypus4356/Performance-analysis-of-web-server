#include "profiler.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <pthread.h>

#define MAX_FUNCTIONS 50

typedef struct {
    char name[64];
    long long total_time_us;
    long long calls;
} ProfileData;

static ProfileData profiles[MAX_FUNCTIONS];
static int profile_count = 0;
static pthread_mutex_t prof_mutex = PTHREAD_MUTEX_INITIALIZER;
static __thread long long thread_local_starts[MAX_FUNCTIONS] = {0};

static long long get_time_us() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (long long)tv.tv_sec * 1000000 + tv.tv_usec;
}

static int get_profile_index(const char* func_name) {
    for (int i = 0; i < profile_count; i++) {
        if (strcmp(profiles[i].name, func_name) == 0) {
            return i;
        }
    }
    if (profile_count < MAX_FUNCTIONS) {
        strncpy(profiles[profile_count].name, func_name, sizeof(profiles[profile_count].name) - 1);
        profiles[profile_count].total_time_us = 0;
        profiles[profile_count].calls = 0;
        return profile_count++;
    }
    return -1;
}

void start_timer(const char* func_name) {
    pthread_mutex_lock(&prof_mutex);
    int idx = get_profile_index(func_name);
    pthread_mutex_unlock(&prof_mutex);
    
    if (idx != -1) {
        thread_local_starts[idx] = get_time_us();
    }
}

void end_timer(const char* func_name) {
    long long end_time = get_time_us();
    
    pthread_mutex_lock(&prof_mutex);
    int idx = get_profile_index(func_name);
    if (idx != -1 && thread_local_starts[idx] > 0) {
        long long elapsed = end_time - thread_local_starts[idx];
        profiles[idx].total_time_us += elapsed;
        profiles[idx].calls++;
    }
    pthread_mutex_unlock(&prof_mutex);
}

static int compare_profiles(const void* a, const void* b) {
    const ProfileData* pa = (const ProfileData*)a;
    const ProfileData* pb = (const ProfileData*)b;
    if (pb->total_time_us > pa->total_time_us) return 1;
    if (pb->total_time_us < pa->total_time_us) return -1;
    return 0;
}

void print_profiler_results() {
    pthread_mutex_lock(&prof_mutex);
    if (profile_count == 0) {
        pthread_mutex_unlock(&prof_mutex);
        return;
    }
    
    qsort(profiles, profile_count, sizeof(ProfileData), compare_profiles);
    
    printf("\n--- Top 3 Time-Consuming Functions ---\n");
    int limit = profile_count < 3 ? profile_count : 3;
    for (int i = 0; i < limit; i++) {
        printf("%d. %s : %.2f ms total (Calls: %lld)\n", 
               i + 1, profiles[i].name, 
               (double)profiles[i].total_time_us / 1000.0, 
               profiles[i].calls);
    }
    printf("--------------------------------------\n");
    pthread_mutex_unlock(&prof_mutex);
}
