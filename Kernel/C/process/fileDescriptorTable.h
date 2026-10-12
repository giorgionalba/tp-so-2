#ifndef FILE_DESCRIPTOR_TABLE_H
#define FILE_DESCRIPTOR_TABLE_H

#include <stdbool.h>
#include <stdint.h>

#include "ipc/pipeRegistry.h"
#include "syscallAbi.h"

#define MAX_FILE_DESCRIPTORS 8

typedef enum {
	IO_CLOSED,
	IO_KEYBOARD,
	IO_SCREEN,
	IO_PIPE_READ_END,
	IO_PIPE_WRITE_END
} IoTarget;

typedef struct {
	IoTarget targets[MAX_FILE_DESCRIPTORS];
	PipeADT pipes[MAX_FILE_DESCRIPTORS];
} FileDescriptorTable;

void fileDescriptorTable_init(FileDescriptorTable *table);

IoTarget fileDescriptorTable_targetOf(const FileDescriptorTable *table, uint64_t fd);

PipeADT fileDescriptorTable_pipeOf(const FileDescriptorTable *table, uint64_t fd);

bool fileDescriptorTable_setPipe(FileDescriptorTable *table, uint64_t fd, PipeADT pipe, PipeEnd end);

void fileDescriptorTable_close(FileDescriptorTable *table, uint64_t fd);

#endif
