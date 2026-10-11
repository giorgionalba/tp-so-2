#include "process/fileDescriptorTable.h"

void fileDescriptorTable_init(FileDescriptorTable *table) {
	for (uint64_t fd = 0; fd < MAX_FILE_DESCRIPTORS; fd++)
		table->targets[fd] = IO_CLOSED;

	table->targets[STDIN] = IO_KEYBOARD;
	table->targets[STDOUT] = IO_SCREEN;
	table->targets[STDERR] = IO_SCREEN;
}

IoTarget fileDescriptorTable_targetOf(const FileDescriptorTable *table, uint64_t fd) {
	return fd < MAX_FILE_DESCRIPTORS ? table->targets[fd] : IO_CLOSED;
}
