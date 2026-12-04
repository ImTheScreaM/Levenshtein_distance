/* Измерение времени работы: динамическое программирование и
 * битовый алгоритм на случайных строках. */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "../include/edit_distance.h"

static double now_ns(void)
{
	struct timespec ts;
	timespec_get(&ts, TIME_UTC);
	return (double)ts.tv_sec * 1e9 + (double)ts.tv_nsec;
}

static void fill(char* s, size_t len)
{
	for(size_t i = 0; i < len; i++) { s[i] = (char)('a' + rand() % 4); }
	s[len] = '\0';
}

int main(void)
{
	static char a[4100], b[4100];
	const size_t lens[] = {8, 16, 32, 64, 256, 1024, 2048};
	srand(7);
	for(size_t k = 0; k < sizeof(lens) / sizeof(lens[0]); k++) {
		size_t len = lens[k];
		fill(a, len); fill(b, len);
		long reps = len <= 64 ? 200000 : (len <= 256 ? 2000 : (len <= 1024 ? 30 : 8));
		uint32_t d1 = 0, d2 = 0;
		volatile uint32_t sink = 0;

		double t0 = now_ns();
		for(long r = 0; r < reps; r++) {
			ed_levenshtein_distance(a, b, &d1);
			sink += d1;
		}
		double t_dp = (now_ns() - t0) / (double)reps;

		double t_bit = -1;
		if(len <= 64) {
			t0 = now_ns();
			for(long r = 0; r < reps; r++) {
				ed_bitparallel_distance(a, b, &d2);
				sink += d2;
			}
			t_bit = (now_ns() - t0) / (double)reps;
		}
		double mem_kb = (double)(len + 1) * (double)(len + 1) * 4.0 / 1024.0;
		printf("BENCH\t%zu\t%.0f\t%.0f\t%.1f\t%u\t%u\n", len, t_dp, t_bit, mem_kb, d1, len <= 64 ? d2 : d1);
		(void)sink;
	}
	return 0;
}
