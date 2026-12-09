#define _POSIX_C_SOURCE 200809
#include "../shiroko.h"
#include <stdint.h>
#include <time.h>

static uint64_t monotonic_ns(void) {
	struct timespec ts;
	if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
		return 0;
	}
	return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}

void since_ns(ShrVm *vm, uint8_t argc, uint8_t argv, ShrSlot* slot) {
	(void)argc;
	(void)argv;
	if (!vm) return;

	uint64_t ns = monotonic_ns();
	slot->tag = SHR_VAL_U64;
	slot->as.u64 = ns;
}
