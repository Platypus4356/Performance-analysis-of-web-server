#ifndef LOGGER_H
#define LOGGER_H

void set_logging(int enable);
long long get_current_time_us();
void log_request_times(long long start_us, long long end_us);
void print_summary();

#endif // LOGGER_H
