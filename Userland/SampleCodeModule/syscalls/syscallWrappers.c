#include <stdint.h>
#include <string.h>
#include "syscalls/syscallWrappers.h"

extern uint64_t int80(uint64_t rdi, ...);

uint64_t putChar(unsigned char character) {
    unsigned char buffer[] = {character};
    return int80(SYS_WRITE, STDOUT, (uint64_t)buffer, 1, 0, 0);
}

uint64_t writeToStdout(const char *buffer, size_t length) {
    return int80(SYS_WRITE, STDOUT, (uint64_t)buffer, length, 0, 0);
}

uint64_t writeToStderr(const char *buffer, size_t length) {
    return int80(SYS_WRITE, STDERR, (uint64_t)buffer, length, 0, 0);
}

int64_t readFromStdin(char *buffer, size_t length) {
    return (int64_t)int80(SYS_READ, STDIN, (uint64_t)buffer, length, 0, 0);
}

void clearShell(void) {
    int80(SYS_CLEAR, 0, 0, 0, 0, 0);
}

uint64_t getTicks(void) {
    return int80(SYS_TICKS, 0, 0, 0, 0, 0);
}

void setFontColor(uint32_t color) {
    int80(SYS_SET_FONT_COLOR, color, 0, 0, 0, 0);
}

void *malloc(size_t size) {
    return (void *)int80(SYS_MALLOC, size, 0, 0, 0, 0);
}

void free(void *allocation) {
    int80(SYS_FREE, (uint64_t)allocation, 0, 0, 0, 0);
}

uint64_t getMemoryInfo(MemoryInfo *info) {
    return int80(SYS_MEM_INFO, (uint64_t)info, 0, 0, 0, 0);
}

int64_t getPid(void) {
    return (int64_t)int80(SYS_GETPID, 0, 0, 0, 0, 0);
}

int64_t createProcess(const char *name, ProcessMain main, uint64_t argc, char *argv[], bool foreground) {
    ProcessRequest request = {
        .name = name,
        .main = main,
        .argc = argc,
        .argv = argv,
        .foreground = foreground,
        .stdinFd = STDIN,
        .stdoutFd = STDOUT,
        .sharesJobWith = OWN_JOB,
    };
    return createProcessFrom(&request);
}

int64_t createProcessFrom(const ProcessRequest *request) {
    return (int64_t)int80(SYS_CREATE_PROCESS, (uint64_t)request, 0, 0, 0, 0);
}

int64_t killProcess(int64_t pid) {
    return (int64_t)int80(SYS_KILL, (uint64_t)pid, 0, 0, 0, 0);
}

int64_t setProcessPriority(int64_t pid, uint64_t priority) {
    return (int64_t)int80(SYS_NICE, (uint64_t)pid, priority, 0, 0, 0);
}

int64_t blockProcess(int64_t pid) {
    return (int64_t)int80(SYS_BLOCK, (uint64_t)pid, 0, 0, 0, 0);
}

int64_t unblockProcess(int64_t pid) {
    return (int64_t)int80(SYS_UNBLOCK, (uint64_t)pid, 0, 0, 0, 0);
}

void yieldCpu(void) {
    int80(SYS_YIELD, 0, 0, 0, 0, 0);
}

int64_t waitForProcess(int64_t pid, int64_t *exitCode) {
    return (int64_t)int80(SYS_WAIT, (uint64_t)pid, (uint64_t)exitCode, 0, 0, 0);
}

uint64_t listProcesses(ProcessInfo *buffer, size_t capacity) {
    return int80(SYS_PROCESS_LIST, (uint64_t)buffer, capacity, 0, 0, 0);
}

int64_t createAnonymousPipe(int64_t descriptors[2]) {
    return (int64_t)int80(SYS_PIPE, (uint64_t)descriptors, 0, 0, 0, 0);
}

int64_t openPipe(const char *name, PipeMode mode) {
    return (int64_t)int80(SYS_PIPE_OPEN, (uint64_t)name, (uint64_t)mode, 0, 0, 0);
}

int64_t closeDescriptor(int64_t descriptor) {
    return (int64_t)int80(SYS_CLOSE, (uint64_t)descriptor, 0, 0, 0, 0);
}

int64_t openSemaphore(const char *name, uint64_t initialValue) {
    return (int64_t)int80(SYS_SEM_OPEN, (uint64_t)name, initialValue, 0, 0, 0);
}

int64_t waitSemaphore(const char *name) {
    return (int64_t)int80(SYS_SEM_WAIT, (uint64_t)name, 0, 0, 0, 0);
}

int64_t postSemaphore(const char *name) {
    return (int64_t)int80(SYS_SEM_POST, (uint64_t)name, 0, 0, 0, 0);
}

int64_t closeSemaphore(const char *name) {
    return (int64_t)int80(SYS_SEM_CLOSE, (uint64_t)name, 0, 0, 0, 0);
}

void printString(const char *str) {
    while (*str)
        putChar((unsigned char)*str++);
}

void printError(const char *text) {
    writeToStderr(text, strlen(text));
}

void printUint64(uint64_t n) {
    if (n == 0) { putChar('0'); return; }
    char buf[20];
    int len = 0;
    while (n > 0) {
        buf[len++] = '0' + (char)(n % 10);
        n /= 10;
    }
    for (int i = len - 1; i >= 0; i--)
        putChar((unsigned char)buf[i]);
}

void printHex64(uint64_t value) {
    const char digits[] = "0123456789ABCDEF";
    for (int i = 15; i >= 0; i--)
        putChar(digits[(value >> (i * 4)) & 0xF]);
}

uint64_t strToUint64(const char *s) {
    while (*s == ' ' || *s == '\t') s++;
    uint64_t result = 0;
    while (*s >= '0' && *s <= '9')
        result = result * 10 + (unsigned char)(*s++ - '0');
    return result;
}

