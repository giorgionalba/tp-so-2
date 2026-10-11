#ifndef FILE_DESCRIPTOR_TABLE_H
#define FILE_DESCRIPTOR_TABLE_H

#include <stdint.h>

#include "syscallAbi.h"

#define MAX_FILE_DESCRIPTORS 8

typedef enum {
	IO_CLOSED,
	IO_KEYBOARD,
	IO_SCREEN
} IoTarget;

typedef struct {
	IoTarget targets[MAX_FILE_DESCRIPTORS];
} FileDescriptorTable;

void fileDescriptorTable_init(FileDescriptorTable *table);

IoTarget fileDescriptorTable_targetOf(const FileDescriptorTable *table, uint64_t fd);

#endif
