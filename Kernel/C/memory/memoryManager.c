#include "memory/memoryManager.h"
#include <stddef.h>
#include <stdint.h>

#define HEADER_UNITS 1
#define MIN_MANAGED_UNITS 2
#define BASE_BLOCK_SIZE 0

typedef union {
	long l;
	long long ll;
	long double ld;
	double d;
	void *p;
	void (*fp)(void);
} Align;

typedef union header {
	struct {
		union header *next;
		uint64_t size;
	} s;
	Align x;
} Header;

typedef struct MemoryManagerCDT {
	Header base; //lista vacia para arrancar
	Header *freep; //puntero a la lista de bloques libres
	uint64_t totalUnits;
	uint64_t freeUnits;
} MemoryManagerCDT;

MemoryManagerADT createMemoryManager(void *restrict memoryForMemoryManager, void *restrict managedMemory, size_t managedMemorySize) {
	if (memoryForMemoryManager == NULL || managedMemory == NULL)
		return NULL;

	MemoryManagerADT mm = (MemoryManagerADT) memoryForMemoryManager;

	//Redondea start para que quede alineado a la estructura Header
	uintptr_t start = (uintptr_t) managedMemory;
	uintptr_t end = start + managedMemorySize;
	start = (start + sizeof(Header) - 1) / sizeof(Header) * sizeof(Header);
	if (end <= start)
		return NULL;

	//Lo que queda, medido en unidades de Header
	size_t units = (end - start) / sizeof(Header);
	if (units < MIN_MANAGED_UNITS)
		return NULL;

	// 3. Lista circular: base -> bloque grande -> base
	Header *first = (Header *) start;
	first->s.size = units;
	first->s.next = &mm->base;
	mm->base.s.size = BASE_BLOCK_SIZE;
	mm->base.s.next = first;
	mm->freep = &mm->base;

	mm->totalUnits = units;
	mm->freeUnits = units;
	return mm;
}

void *allocMemory(MemoryManagerADT restrict memoryManager, size_t memoryToAllocate) {
	MemoryManagerADT mm = memoryManager;
	if (mm == NULL || memoryToAllocate == 0 || memoryToAllocate > mm->totalUnits * sizeof(Header))
		return NULL;

	//Unidades necesarias: las del pedido redondeadas para arriba + 1 del header
	size_t nunits = (memoryToAllocate + sizeof(Header) - 1) / sizeof(Header) + HEADER_UNITS;

	// Recorrer la lista circular desde freep (next fit)
	Header *prevp = mm->freep;
	for (Header *p = prevp->s.next;; prevp = p, p = p->s.next) {
		if (p->s.size >= nunits) {
			if (p->s.size == nunits) {		// 3a. justo: se saca de la lista
				prevp->s.next = p->s.next;
			} else {						// 3b. grande: se entrega la COLA del bloque
				p->s.size -= nunits;
				p += p->s.size;
				p->s.size = nunits;
			}
			mm->freep = prevp;
			mm->freeUnits -= nunits;
			return (void *) (p + HEADER_UNITS);		// 4. lo que esta despues del header
		}
		if (p == mm->freep)					// dio la vuelta entera: no hay lugar
			return NULL;
	}
}

void freeMemory(MemoryManagerADT restrict memoryManager, void *allocation) {
	MemoryManagerADT mm = memoryManager;
	if (mm == NULL || allocation == NULL)
		return;

	Header *bp = (Header *) allocation - HEADER_UNITS;	// 1. apuntar al header
	Header *p;

	// 2. Buscar p tal que bp quede entre p y p->s.next (lista ordenada por direccion)
	for (p = mm->freep; !(bp > p && bp < p->s.next); p = p->s.next) {
		if (p >= p->s.next && (bp > p || bp < p->s.next))
			break;							// bp va al principio o al final de la lista
		if (bp == p)
			return;							// ya estaba libre: double free
	}
	if (bp >= p && bp < p + p->s.size)
		return;								// bp cae dentro de un bloque libre: double free

	mm->freeUnits += bp->s.size;

	// 3. Fusionar con el siguiente
	if (bp + bp->s.size == p->s.next && p->s.next != &mm->base) {
		bp->s.size += p->s.next->s.size;
		bp->s.next = p->s.next->s.next;
	} else {
		bp->s.next = p->s.next;
	}

	// 4. Fusionar con el anterior
	if (p + p->s.size == bp && p != &mm->base) {
		p->s.size += bp->s.size;
		p->s.next = bp->s.next;
	} else {
		p->s.next = bp;
	}

	mm->freep = p;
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
