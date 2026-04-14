#ifndef PROFILER_H
#define PROFILER_H

void start_timer(const char* func_name);
void end_timer(const char* func_name);
void print_profiler_results();

#endif // PROFILER_H
