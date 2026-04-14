#ifndef THREAD_POOL_H
#define THREAD_POOL_H

void init_thread_pool(int num_threads);
void enqueue_request(int client_fd);
void destroy_thread_pool();

#endif // THREAD_POOL_H
