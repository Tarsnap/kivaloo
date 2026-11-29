#define _GNU_SOURCE
#include <sys/time.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static struct timeval fake_now;

int
fake_monoclock_get(struct timeval * tv)
{

	*tv = fake_now;
	return (0);
}

#define monoclock_get fake_monoclock_get

#include "../lib/bench/bench.c"

static void
settime(int sec, int usec)
{

	fake_now.tv_sec = sec;
	fake_now.tv_usec = usec;
}

int
main(void)
{
	struct bench * B;
	uint64_t * ticks;
	int done = 0;
	int i;
	int bad = 0;

	/* Start at t = 0, then tick once per millisecond until t = 2. */
	settime(0, 0);
	if ((B = bench_init(0, 5)) == NULL)
		return (2);
	for (i = 0; i < 2000; i++) {
		settime(i / 1000, (i % 1000) * 1000);
		if (bench_tick(B, &done))
			return (2);
	}

	/* Server stall: first tick after t = 7. */
	settime(7, 0);
	if (bench_tick(B, &done))
		return (2);

	ticks = bench_get_ticks(B);
	for (i = 0; i < 5; i++)
		printf("tick[%d]=%llu\n", i,
		    (unsigned long long)ticks[i]);
	printf("done=%d mean=%llu median=%llu\n", done,
	    (unsigned long long)bench_mean(B),
	    (unsigned long long)bench_median(B));

	bad |= ticks[0] != 1001;
	bad |= ticks[1] != 999;
	bad |= ticks[2] != 0;
	bad |= ticks[3] != 0;
	bad |= ticks[4] != 0;
	bad |= done != 1;
	bad |= bench_mean(B) != 400;

	bench_free(B);
	return (bad ? 1 : 0);
}
