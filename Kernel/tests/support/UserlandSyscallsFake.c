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
#define PIPE_NAME_CAPACITY 32
#define OPENED_PIPE_DESCRIPTOR 5
#define NO_DESCRIPTOR (-1)

typedef struct {
	char text[OUTPUT_CAPACITY];
	size_t length;
} Output;

typedef struct {
	char text[OUTPUT_CAPACITY];
	size_t length;
	size_t position;
} Input;

static Output standardOutput;
static Output standardError;
static Input standardInput;
static size_t stdinChunkSize;
static bool stdoutShouldFail;
static size_t stdoutByteLimit;
static int64_t currentPid;
static uint64_t currentTicks;
static ProcessInfo listedProcesses[MAX_PROCESSES];
static size_t listedCount;
static MemoryInfo memoryStatus;
static bool memoryStatusIsReadable;
static int64_t processCallResult;
static RecordedProcessCall lastProcessCall;
static bool screenWasCleared;
static bool openPipeShouldFail;
static char lastOpenedPipeName[PIPE_NAME_CAPACITY];
static int64_t lastOpenedPipeMode;
static Input pipeContent;
static Output pipeWritten;
static bool descriptorWasClosed;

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
	memset(&standardInput, 0, sizeof(standardInput));
	stdinChunkSize = 0;
	stdoutShouldFail = false;
	stdoutByteLimit = SIZE_MAX;
	currentPid = 0;
	currentTicks = 0;
	listedCount = 0;
	memoryStatus = (MemoryInfo) {0, 0, 0};
	memoryStatusIsReadable = true;
	processCallResult = SYSCALL_SUCCESS;
	lastProcessCall = (RecordedProcessCall) {.call = NO_PROCESS_CALL};
	screenWasCleared = false;
	openPipeShouldFail = false;
	memset(lastOpenedPipeName, 0, sizeof(lastOpenedPipeName));
	lastOpenedPipeMode = NO_DESCRIPTOR;
	memset(&pipeContent, 0, sizeof(pipeContent));
	memset(&pipeWritten, 0, sizeof(pipeWritten));
	descriptorWasClosed = false;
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

void userlandFakeSetTheStdin(const char *text) {
	standardInput.length = strlen(text);
	memcpy(standardInput.text, text, standardInput.length);
	standardInput.position = 0;
}

void userlandFakeSetTheStdinChunkSize(size_t size) {
	stdinChunkSize = size;
}

void userlandFakeMakeStdoutFail(void) {
	stdoutShouldFail = true;
}

void userlandFakeMakeStdoutFailOnceItHoldsBytes(size_t bytes) {
	stdoutByteLimit = bytes;
}

void userlandFakeSetThePid(int64_t pid) {
	currentPid = pid;
}

void userlandFakeMakeOpenPipeFail(void) {
	openPipeShouldFail = true;
}

void userlandFakeSetThePipeContent(const char *text) {
	pipeContent.length = strlen(text);
	memcpy(pipeContent.text, text, pipeContent.length);
	pipeContent.position = 0;
}

const char *userlandFakeStdout(void) {
	return standardOutput.text;
}

const char *userlandFakeStderr(void) {
	return standardError.text;
}

const char *userlandFakeWrittenToThePipe(void) {
	return pipeWritten.text;
}

RecordedProcessCall userlandFakeLastProcessCall(void) {
	return lastProcessCall;
}

bool userlandFakeScreenWasCleared(void) {
	return screenWasCleared;
}

bool userlandFakeDescriptorWasClosed(void) {
	return descriptorWasClosed;
}

const char *userlandFakeLastOpenedPipeName(void) {
	return lastOpenedPipeName;
}

int64_t userlandFakeLastOpenedPipeMode(void) {
	return lastOpenedPipeMode;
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

int64_t readFromStdin(char *buffer, size_t length) {
	size_t available = standardInput.length - standardInput.position;
	size_t count = available < length ? available : length;

	if (stdinChunkSize != 0 && count > stdinChunkSize)
		count = stdinChunkSize;
	memcpy(buffer, standardInput.text + standardInput.position, count);
	standardInput.position += count;
	return (int64_t) count;
}

uint64_t writeToStdout(const char *buffer, size_t length) {
	if (stdoutShouldFail || standardOutput.length >= stdoutByteLimit)
		return (uint64_t) -1;

	append(&standardOutput, buffer, length);
	return length;
}

int64_t getPid(void) {
	return currentPid;
}

uint64_t getTicks(void) {
	return currentTicks++;
}

int64_t openPipe(const char *name, PipeMode mode) {
	if (openPipeShouldFail)
		return NO_DESCRIPTOR;

	strncpy(lastOpenedPipeName, name, PIPE_NAME_CAPACITY - 1);
	lastOpenedPipeMode = (int64_t) mode;
	return OPENED_PIPE_DESCRIPTOR;
}

int64_t readFromDescriptor(int64_t descriptor, char *buffer, size_t length) {
	size_t available = pipeContent.length - pipeContent.position;
	size_t count = available < length ? available : length;

	memcpy(buffer, pipeContent.text + pipeContent.position, count);
	pipeContent.position += count;
	return (int64_t) count;
}

int64_t writeToDescriptor(int64_t descriptor, const char *buffer, size_t length) {
	append(&pipeWritten, buffer, length);
	return (int64_t) length;
}

int64_t closeDescriptor(int64_t descriptor) {
	descriptorWasClosed = true;
	return SYSCALL_SUCCESS;
}
