#include "process/jobControl.h"
#include "process/processTable.h"

static Pid foregroundJob;

static bool isForegroundChild(const ProcessControlBlock *process) {
	return process->pid != SHELL_PID && jobControl_isInTheForeground(process);
}

static bool isMemberOf(const ProcessControlBlock *process, Pid jobId) {
	return process_isAlive(process) && process->jobId == jobId && process->parentPid == SHELL_PID;
}

static bool wantsOwnJob(const ProcessRequest *request) {
	return request->sharesJobWith == OWN_JOB;
}

static bool canShareTheJobOf(Pid partnerPid, Pid creatorPid) {
	const ProcessControlBlock *partner = processTable_findAlive(partnerPid);
	return partner != NULL && partner->parentPid == creatorPid;
}

static void startOwnJob(ProcessControlBlock *process, const ProcessControlBlock *creator, bool foreground) {
	bool takesTheForeground = foreground && jobControl_isInTheForeground(creator);

	process->jobId = takesTheForeground && creator->pid != SHELL_PID ? creator->jobId : process->pid;
	if (takesTheForeground && creator->pid == SHELL_PID)
		foregroundJob = process->jobId;
}

static bool hasAnotherMember(Pid jobId, const ProcessControlBlock *leaving) {
	for (size_t i = 0; i < MAX_PROCESSES; i++) {
		const ProcessControlBlock *process = processTable_at(i);
		if (process != leaving && isMemberOf(process, jobId))
			return true;
	}
	return false;
}

static void sendTheJobToTheBackground(Pid jobId) {
	for (size_t i = 0; i < MAX_PROCESSES; i++) {
		ProcessControlBlock *process = processTable_at(i);
		if (process->state != FREE && process->jobId == jobId)
			process->jobId = process->pid;
	}
}

void jobControl_init(ProcessControlBlock *shell) {
	shell->jobId = SHELL_PID;
	foregroundJob = SHELL_PID;
}

bool jobControl_acceptsRequest(const ProcessRequest *request, Pid creatorPid) {
	return wantsOwnJob(request) || canShareTheJobOf(request->sharesJobWith, creatorPid);
}

void jobControl_assign(ProcessControlBlock *process, const ProcessRequest *request) {
	if (wantsOwnJob(request))
		startOwnJob(process, processTable_find(process->parentPid), request->foreground);
	else
		process->jobId = processTable_find(request->sharesJobWith)->jobId;
}

void jobControl_leave(const ProcessControlBlock *leaving) {
	if (!isMemberOf(leaving, foregroundJob) || hasAnotherMember(foregroundJob, leaving))
		return;

	sendTheJobToTheBackground(foregroundJob);
	foregroundJob = SHELL_PID;
}

bool jobControl_isInTheForeground(const ProcessControlBlock *process) {
	return process_isAlive(process) && process->jobId == foregroundJob;
}

size_t jobControl_collectTheForeground(Pid foreground[]) {
	size_t count = 0;

	for (size_t i = 0; i < MAX_PROCESSES; i++) {
		const ProcessControlBlock *process = processTable_at(i);
		if (isForegroundChild(process))
			foreground[count++] = process->pid;
	}
	return count;
}
