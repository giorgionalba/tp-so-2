#ifndef BLOCKER_FAKE_H
#define BLOCKER_FAKE_H

#include <stdbool.h>
#include <stdint.h>

#include "sync/blocker.h"

#define BLOCKER_FAKE_MAX_RECORDED_WAKES 8

typedef void (*BlockAction)(void);

void blockerFakeReset(int64_t currentProcess);

Blocker blockerFake(void);

void blockerFakeSetCurrentProcess(int64_t process);

void blockerFakeOnBlock(BlockAction action);

void blockerFakeMarkAsNotBlocked(int64_t process);

void blockerFakeLeaveWithoutAWaitNode(int64_t process);

int blockerFakeBlockCalls(void);

int blockerFakeWakeCalls(void);

int64_t blockerFakeWokenProcess(int index);

bool blockerFakeInterruptsEnabledWhileBlocked(void);

#endif
