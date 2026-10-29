#ifndef JOB_CONTROL_H
#define JOB_CONTROL_H

#include <stdbool.h>
#include <stddef.h>

#include "process/process.h"
#include "processAbi.h"

void jobControl_init(ProcessControlBlock *shell);

bool jobControl_acceptsRequest(const ProcessRequest *request, Pid creatorPid);

void jobControl_assign(ProcessControlBlock *process, const ProcessRequest *request);

void jobControl_leave(const ProcessControlBlock *leaving);

bool jobControl_isInTheForeground(const ProcessControlBlock *process);

size_t jobControl_collectTheForeground(Pid foreground[]);

#endif
