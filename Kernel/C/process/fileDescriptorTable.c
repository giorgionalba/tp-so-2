#include <stddef.h>

#include "process/fileDescriptorTable.h"

static bool isInTheTable(uint64_t fd) {
	return fd < MAX_FILE_DESCRIPTORS;
}

static void point(FileDescriptorTable *table, uint64_t fd, IoTarget target, PipeADT pipe) {
	table->targets[fd] = target;
	table->pipes[fd] = pipe;
}

void fileDescriptorTable_init(FileDescriptorTable *table) {
	for (uint64_t fd = 0; fd < MAX_FILE_DESCRIPTORS; fd++)
		point(table, fd, IO_CLOSED, NULL);

	table->targets[STDIN] = IO_KEYBOARD;
	table->targets[STDOUT] = IO_SCREEN;
	table->targets[STDERR] = IO_SCREEN;
}

IoTarget fileDescriptorTable_targetOf(const FileDescriptorTable *table, uint64_t fd) {
	return isInTheTable(fd) ? table->targets[fd] : IO_CLOSED;
}

PipeADT fileDescriptorTable_pipeOf(const FileDescriptorTable *table, uint64_t fd) {
	return isInTheTable(fd) ? table->pipes[fd] : NULL;
}

bool fileDescriptorTable_setPipe(FileDescriptorTable *table, uint64_t fd, PipeADT pipe, PipeEnd end) {
	if (!isInTheTable(fd))
		return false;

	point(table, fd, end == PIPE_READ_END ? IO_PIPE_READ_END : IO_PIPE_WRITE_END, pipe);
	return true;
}

void fileDescriptorTable_close(FileDescriptorTable *table, uint64_t fd) {
	if (isInTheTable(fd))
		point(table, fd, IO_CLOSED, NULL);
}
