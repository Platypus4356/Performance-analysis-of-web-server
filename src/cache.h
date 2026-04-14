#ifndef CACHE_H
#define CACHE_H

void init_cache(const char* filepath);
const char* get_cached_response();
void free_cache();

#endif // CACHE_H
