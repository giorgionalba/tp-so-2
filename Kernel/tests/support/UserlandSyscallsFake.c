#include <string.h>

#include "libc/formatter.h"
#include "libc/stdio.h"
#include "support/UserlandSyscallsFake.h"
#include "syscalls/syscallWrappers.h"

#define OUTPUT_CAPACITY 4096
#define HEX_DIGITS "0123456789ABCDEF"
#define HEX_DIGITS_IN_UINT64 16
#define BITS_PER_HEX_DIGIT 4
#define HEX_DIGIT_MASK 0xF
#define SYSCALL_SUCCESS 0
#define SYSCALL_FAILURE (-1)

typedef struct {
	char text[OUTPUT_CAPACITY];
	size_t length;
} Output;

static Output standardOutput;
static Output standardError;
static ProcessInfo listedProcesses[MAX_PROCESSES];
static size_t listedCount;
static MemoryInfo memoryStatus;
static bool memoryStatusIsReadable;
static int64_t processCallResult;
static RecordedProcessCall lastProcessCall;
static bool screenWasCleared;

static void append(Output *output, const char *text, size_t length) {
	size_t room = OUTPUT_CAPACITY - 1 - output->length;
	size_t copied = length < room ? length : room;

	memcpy(output->text + output->length, text, copied);
	output->length += copied;
	output->text[output->length] = '\0';
}

static int64_t recordProcessCall(ProcessCall call, int64_t pid, uint64_t priority) {
	lastProcessCall = (RecordedProcessCall) {.call = call, .pid = pid, .priority = priority};
	return processCallResult;
}

void userlandFakeReset(void) {
	memset(&standardOutput, 0, sizeof(standardOutput));
	memset(&standardError, 0, sizeof(standardError));
	listedCount = 0;
	memoryStatus = (MemoryInfo) {0, 0, 0};
	memoryStatusIsReadable = true;
	processCallResult = SYSCALL_SUCCESS;
	lastProcessCall = (RecordedProcessCall) {.call = NO_PROCESS_CALL};
	screenWasCleared = false;
}

void userlandFakeListTheProcesses(const ProcessInfo *processes, size_t count) {
	memcpy(listedProcesses, processes, count * sizeof(ProcessInfo));
	listedCount = count;
}

void userlandFakeSetTheMemoryStatus(MemoryInfo status) {
	memoryStatus = status;
}

void userlandFakeMakeTheMemoryStatusUnreadable(void) {
	memoryStatusIsReadable = false;
}

void userlandFakeMakeProcessCallsFail(void) {
	processCallResult = SYSCALL_FAILURE;
}

const char *userlandFakeStdout(void) {
	return standardOutput.text;
}

const char *userlandFakeStderr(void) {
	return standardError.text;
}

RecordedProcessCall userlandFakeLastProcessCall(void) {
	return lastProcessCall;
}

bool userlandFakeScreenWasCleared(void) {
	return screenWasCleared;
}

uint64_t putChar(unsigned char character) {
	char text[] = {(char) character};
	append(&standardOutput, text, sizeof(text));
	return sizeof(text);
}

void printString(const char *text) {
	append(&standardOutput, text, strlen(text));
}

void printError(const char *text) {
	append(&standardError, text, strlen(text));
}

void printUint64(uint64_t number) {
	char digits[DECIMAL_TEXT_CAPACITY];
	append(&standardOutput, digits, formatUnsignedDecimal(digits, DECIMAL_TEXT_CAPACITY, number));
}

void printHex64(uint64_t value) {
	for (int digit = HEX_DIGITS_IN_UINT64 - 1; digit >= 0; digit--)
		putChar(HEX_DIGITS[(value >> (digit * BITS_PER_HEX_DIGIT)) & HEX_DIGIT_MASK]);
}

void clearShell(void) {
	screenWasCleared = true;
}

uint64_t getMemoryStatus(MemoryInfo *info) {
	if (!memoryStatusIsReadable)
		return (uint64_t) SYSCALL_FAILURE;

	*info = memoryStatus;
	return SYSCALL_SUCCESS;
}

uint64_t listProcesses(ProcessInfo *buffer, size_t capacity) {
	size_t count = listedCount < capacity ? listedCount : capacity;
	memcpy(buffer, listedProcesses, count * sizeof(ProcessInfo));
	return count;
}

int64_t killProcess(int64_t pid) {
	return recordProcessCall(KILL_CALL, pid, 0);
}

int64_t setProcessPriority(int64_t pid, uint64_t priority) {
	return recordProcessCall(NICE_CALL, pid, priority);
}

int64_t blockProcess(int64_t pid) {
	return recordProcessCall(BLOCK_CALL, pid, 0);
}

int64_t unblockProcess(int64_t pid) {
	return recordProcessCall(UNBLOCK_CALL, pid, 0);
}
