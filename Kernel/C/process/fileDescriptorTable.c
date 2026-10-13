#include <stddef.h>

#include "process/fileDescriptorTable.h"

static bool isInTheTable(uint64_t fd) {
	return fd < MAX_FILE_DESCRIPTORS;
}

static void point(FileDescriptorTable *table, uint64_t fd, IoTarget target, PipeADT pipe) {
	table->targets[fd] = target;
	table->pipes[fd] = pipe;
	table->closeOnSpawn[fd] = false;
}

static void copyEntry(FileDescriptorTable *to, uint64_t toFd, const FileDescriptorTable *from, uint64_t fromFd) {
	point(to, toFd, from->targets[fromFd], from->pipes[fromFd]);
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

int64_t fileDescriptorTable_firstFree(const FileDescriptorTable *table) {
	for (uint64_t fd = 0; fd < MAX_FILE_DESCRIPTORS; fd++) {
		if (table->targets[fd] == IO_CLOSED)
			return (int64_t) fd;
	}
	return NO_FREE_DESCRIPTOR;
}

bool fileDescriptorTable_inherit(FileDescriptorTable *child, const FileDescriptorTable *parent, uint64_t stdinFd, uint64_t stdoutFd) {
	if (!isInTheTable(stdinFd) || !isInTheTable(stdoutFd))
		return false;

	for (uint64_t fd = 0; fd < MAX_FILE_DESCRIPTORS; fd++) {
		if (parent->closeOnSpawn[fd])
			point(child, fd, IO_CLOSED, NULL);
		else
			copyEntry(child, fd, parent, fd);
	}

	copyEntry(child, STDIN, parent, stdinFd);
	copyEntry(child, STDOUT, parent, stdoutFd);
	return true;
}

void fileDescriptorTable_markCloseOnSpawn(FileDescriptorTable *table, uint64_t fd) {
	if (isInTheTable(fd))
		table->closeOnSpawn[fd] = true;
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
