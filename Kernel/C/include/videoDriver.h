#ifndef VIDEO_DRIVER_H
#define VIDEO_DRIVER_H

#include <stdint.h>

struct vbe_mode_info_structure {
	uint16_t attributes;
	uint8_t  window_a;
	uint8_t  window_b;
	uint16_t granularity;
	uint16_t window_size;
	uint16_t segment_a;
	uint16_t segment_b;
	uint32_t win_func_ptr;
	uint16_t pitch;
	uint16_t width;
	uint16_t height;
	uint8_t  w_char;
	uint8_t  y_char;
	uint8_t  planes;
	uint8_t  bpp;
	uint8_t  banks;
	uint8_t  memory_model;
	uint8_t  bank_size;
	uint8_t  image_pages;
	uint8_t  reserved0;

	uint8_t  red_mask;
	uint8_t  red_position;
	uint8_t  green_mask;
	uint8_t  green_position;
	uint8_t  blue_mask;
	uint8_t  blue_position;
	uint8_t  reserved_mask;
	uint8_t  reserved_position;
	uint8_t  direct_color_attributes;

	uint32_t framebuffer;
	uint32_t off_screen_mem_off;
	uint16_t off_screen_mem_size;
	uint8_t  reserved1[206];
} __attribute__((packed));

typedef struct vbe_mode_info_structure *VBEInfoPtr;

extern VBEInfoPtr VBE_mode_info;

uint64_t vdGetScreenWidth(void);
uint64_t vdGetScreenHeight(void);
void     vdPutPixel(uint32_t color, uint64_t x, uint64_t y);
void     vdClear(void);
int      vdPutChar(unsigned char c);
int      vdPrint(const char *str);
void     vdDelete(void);
void     vdSetFontSize(uint64_t size);
uint64_t vdGetFontSize(void);
void     vdChangeFontColor(uint32_t color);
void     vdChangeBackgColor(uint32_t color);
void     vdPrintHex(uint64_t value);

#endif
