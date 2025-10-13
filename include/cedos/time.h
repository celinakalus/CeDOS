#ifndef INCLUDE_CEDOS_TIME_H
#define INCLUDE_CEDOS_TIME_H

typedef struct {
	int year;
	int month;
	int day;

	int hour;
	int minute;
	int second;
} datetime_t;

void sleep(int msec);
int sc_time_get_ticks(void);
int time_now(datetime_t *buffer);

#endif
