#include "process/processTable.h"

static ProcessControlBlock table[MAX_PROCESSES];

void processTable_init(void) {
	for (size_t i = 0; i < MAX_PROCESSES; i++)
		table[i].state = FREE;
}

ProcessControlBlock *processTable_reserve(Pid pid) {
	for (size_t i = 0; i < MAX_PROCESSES; i++) {
		if (table[i].state == FREE) {
			table[i] = (ProcessControlBlock) {.pid = pid, .state = NEW};
			return &table[i];
		}
	}
	return NULL;
}

ProcessControlBlock *processTable_find(Pid pid) {
	for (size_t i = 0; i < MAX_PROCESSES; i++) {
		if (table[i].state != FREE && table[i].pid == pid)
			return &table[i];
	}
	return NULL;
}

ProcessControlBlock *processTable_findAlive(Pid pid) {
	ProcessControlBlock *process = processTable_find(pid);
	return process != NULL && process_isAlive(process) ? process : NULL;
}

WaitNode *processTable_waitNodeOf(Pid pid) {
	ProcessControlBlock *process = processTable_find(pid);
	return process == NULL ? NULL : &process->waitNode;
}

ProcessControlBlock *processTable_at(size_t index) {
	return index < MAX_PROCESSES ? &table[index] : NULL;
}

void processTable_release(ProcessControlBlock *process) {
	process->state = FREE;
}
