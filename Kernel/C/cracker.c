#include <stdint.h>
#include <cracker.h>

static uint64_t targetHash = 0;

void cracker_setHash(uint64_t hash) {
    targetHash = hash;
}

uint64_t cracker_getHash(void) {
    return targetHash;
}
