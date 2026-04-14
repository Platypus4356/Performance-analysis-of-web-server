#include "cache.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *cached_html = NULL;

void init_cache(const char* filepath) {
    FILE *f = fopen(filepath, "r");
    if (!f) {
        cached_html = strdup("<html><body><h1>404 Not Found</h1></body></html>");
        return;
    }
    
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    
    cached_html = malloc(size + 1);
    if (cached_html) {
        size_t res = fread(cached_html, 1, size, f);
        if (res != size) {}
        cached_html[size] = '\0';
    }
    fclose(f);
}

const char* get_cached_response() {
    return cached_html;
}

void free_cache() {
    if (cached_html) {
        free(cached_html);
        cached_html = NULL;
    }
}
