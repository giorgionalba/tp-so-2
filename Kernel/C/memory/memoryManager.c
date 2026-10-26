#include "memory/memoryManager.h"
#include <stddef.h>
#include <stdint.h>

#define HEADER_UNITS 1
#define MIN_MANAGED_UNITS 2
#define SENTINEL_UNITS 0

typedef union {
	long asLong;
	long long asLongLong;
	long double asLongDouble;
	double asDouble;
	void *asPointer;
	void (*asFunctionPointer)(void);
} StrictestAlignment;

typedef union Header {
	struct {
		union Header *next;
		uint64_t units;
	} block;
	StrictestAlignment alignment;
} Header;

typedef struct MemoryManagerCDT {
	Header sentinel; //lista vacia para arrancar
	Header *searchStart; //puntero a la lista de bloques libres
	uint64_t totalUnits;
	uint64_t freeUnits;
} MemoryManagerCDT;

MemoryManagerADT createMemoryManager(void *restrict memoryForMemoryManager, void *restrict managedMemory, size_t managedMemorySize) {
	if (memoryForMemoryManager == NULL || managedMemory == NULL)
		return NULL;

	MemoryManagerADT manager = (MemoryManagerADT) memoryForMemoryManager;

	//Redondea managedStart para que quede alineado a la estructura Header
	uintptr_t managedStart = (uintptr_t) managedMemory;
	uintptr_t managedEnd = managedStart + managedMemorySize;
	managedStart = (managedStart + sizeof(Header) - 1) / sizeof(Header) * sizeof(Header);
	if (managedEnd <= managedStart)
		return NULL;

	//Lo que queda, medido en unidades de Header
	size_t managedUnits = (managedEnd - managedStart) / sizeof(Header);
	if (managedUnits < MIN_MANAGED_UNITS)
		return NULL;

	// 3. Lista circular: sentinel -> bloque grande -> sentinel
	Header *wholeBlock = (Header *) managedStart;
	wholeBlock->block.units = managedUnits;
	wholeBlock->block.next = &manager->sentinel;
	manager->sentinel.block.units = SENTINEL_UNITS;
	manager->sentinel.block.next = wholeBlock;
	manager->searchStart = &manager->sentinel;

	manager->totalUnits = managedUnits;
	manager->freeUnits = managedUnits;
	return manager;
}

void *allocMemory(MemoryManagerADT restrict memoryManager, size_t memoryToAllocate) {
	MemoryManagerADT manager = memoryManager;
	if (manager == NULL || memoryToAllocate == 0 || memoryToAllocate > manager->totalUnits * sizeof(Header))
		return NULL;

	//Unidades necesarias: las del pedido redondeadas para arriba + 1 del header
	size_t requiredUnits = (memoryToAllocate + sizeof(Header) - 1) / sizeof(Header) + HEADER_UNITS;

	// Recorrer la lista circular desde searchStart (next fit)
	Header *previous = manager->searchStart;
	for (Header *candidate = previous->block.next;; previous = candidate, candidate = candidate->block.next) {
		if (candidate->block.units >= requiredUnits) {
			if (candidate->block.units == requiredUnits) {		// 3a. justo: se saca de la lista
				previous->block.next = candidate->block.next;
			} else {						// 3b. grande: se entrega la COLA del bloque
				candidate->block.units -= requiredUnits;
				candidate += candidate->block.units;
				candidate->block.units = requiredUnits;
			}
			manager->searchStart = previous;
			manager->freeUnits -= requiredUnits;
			return (void *) (candidate + HEADER_UNITS);		// 4. lo que esta despues del header
		}
		if (candidate == manager->searchStart)					// dio la vuelta entera: no hay lugar
			return NULL;
	}
}

void freeMemory(MemoryManagerADT restrict memoryManager, void *allocation) {
	MemoryManagerADT manager = memoryManager;
	if (manager == NULL || allocation == NULL)
		return;

	Header *freed = (Header *) allocation - HEADER_UNITS;	// 1. apuntar al header
	Header *previousFree;

	// 2. Buscar previousFree tal que freed quede entre previousFree y previousFree->block.next (lista ordenada por direccion)
	for (previousFree = manager->searchStart; !(freed > previousFree && freed < previousFree->block.next); previousFree = previousFree->block.next) {
		if (previousFree >= previousFree->block.next && (freed > previousFree || freed < previousFree->block.next))
			break;							// freed va al principio o al final de la lista
		if (freed == previousFree)
			return;							// ya estaba libre: double free
	}
	if (freed >= previousFree && freed < previousFree + previousFree->block.units)
		return;								// freed cae dentro de un bloque libre: double free

	manager->freeUnits += freed->block.units;

	// 3. Fusionar con el siguiente
	if (freed + freed->block.units == previousFree->block.next && previousFree->block.next != &manager->sentinel) {
		freed->block.units += previousFree->block.next->block.units;
		freed->block.next = previousFree->block.next->block.next;
	} else {
		freed->block.next = previousFree->block.next;
	}

	// 4. Fusionar con el anterior
	if (previousFree + previousFree->block.units == freed && previousFree != &manager->sentinel) {
		previousFree->block.units += freed->block.units;
		previousFree->block.next = freed->block.next;
	} else {
		previousFree->block.next = freed;
	}

	manager->searchStart = previousFree;
}

MemoryInfo getMemoryInfo(MemoryManagerADT memoryManager) {
	MemoryInfo info = {0, 0, 0};
	if (memoryManager == NULL)
		return info;

	info.total = memoryManager->totalUnits * sizeof(Header);
	info.free = memoryManager->freeUnits * sizeof(Header);
	info.used = info.total - info.free;
	return info;
}
