#include "process/jobControl.h"
#include "process/processTable.h"

static bool isForegroundChildOfTheShell(const ProcessControlBlock *process) {
	return jobControl_isInTheForeground(process) && process->parentPid == SHELL_PID;
}

static bool anotherCommandIsInTheForeground(const ProcessControlBlock *leaving) {
	for (size_t i = 0; i < MAX_PROCESSES; i++) {
		const ProcessControlBlock *process = processTable_at(i);
		if (process != leaving && isForegroundChildOfTheShell(process))
			return true;
	}
	return false;
}

static void sendEveryoneButTheShellToTheBackground(void) {
	for (size_t i = 0; i < MAX_PROCESSES; i++) {
		ProcessControlBlock *process = processTable_at(i);
		if (process->pid != SHELL_PID)
			process->foreground = false;
	}
}

void jobControl_init(ProcessControlBlock *shell) {
	shell->foreground = true;
}

void jobControl_assign(ProcessControlBlock *process, const ProcessRequest *request) {
	const ProcessControlBlock *creator = processTable_find(process->parentPid);
	process->foreground = request->foreground && jobControl_isInTheForeground(creator);
}

void jobControl_leave(const ProcessControlBlock *leaving) {
	if (isForegroundChildOfTheShell(leaving) && !anotherCommandIsInTheForeground(leaving))
		sendEveryoneButTheShellToTheBackground();
}

bool jobControl_isInTheForeground(const ProcessControlBlock *process) {
	return process_isAlive(process) && process->foreground;
}

size_t jobControl_collectTheForeground(Pid foreground[]) {
	size_t count = 0;

	for (size_t i = 0; i < MAX_PROCESSES; i++) {
		const ProcessControlBlock *process = processTable_at(i);
		if (process->pid != SHELL_PID && jobControl_isInTheForeground(process))
			foreground[count++] = process->pid;
	}
	return count;
}
