#ifndef SYSCALL_WRAPPERS_H
#define SYSCALL_WRAPPERS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "memoryInfo.h"
#include "processAbi.h"
#include "processInfo.h"
#include "syscallAbi.h"

#define DEFAULT_FONT_COLOR 0xFFFFFF
#define RED_FONT_COLOR 0xFF0000

uint64_t putChar(unsigned char character);
uint64_t writeToStdout(const char *buffer, size_t length);
uint64_t writeToStderr(const char *buffer, size_t length);
int64_t  readFromStdin(char *buffer, size_t length);
int64_t  readFromDescriptor(int64_t descriptor, char *buffer, size_t length);
int64_t  writeToDescriptor(int64_t descriptor, const char *buffer, size_t length);
void     clearShell(void);
uint64_t getTicks(void);
void     setFontColor(uint32_t color);
uint64_t getMemoryStatus(MemoryInfo *info);
int64_t  getPid(void);
int64_t  createProcess(const char *name, ProcessMain main, uint64_t argc, char *argv[], bool foreground);
int64_t  createProcessFrom(const ProcessRequest *request);
void     exitProcess(int64_t exitCode);
int64_t  killProcess(int64_t pid);
int64_t  setProcessPriority(int64_t pid, uint64_t priority);
int64_t  blockProcess(int64_t pid);
int64_t  unblockProcess(int64_t pid);
void     yieldCpu(void);
int64_t  waitForProcess(int64_t pid, int64_t *exitCode);
uint64_t listProcesses(ProcessInfo *buffer, size_t capacity);
int64_t  createAnonymousPipe(int64_t descriptors[2]);
int64_t  openPipe(const char *name, PipeMode mode);
int64_t  closeDescriptor(int64_t descriptor);
int64_t  openSemaphore(const char *name, uint64_t initialValue);
int64_t  waitSemaphore(const char *name);
int64_t  postSemaphore(const char *name);
int64_t  closeSemaphore(const char *name);

#endif
