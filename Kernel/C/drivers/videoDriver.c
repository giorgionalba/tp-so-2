#include "drivers/modernDos.h"
#include "drivers/textCursor.h"
#include "drivers/videoDriver.h"
#include "lib/memUtils.h"

#define VBE_MODE_INFO_ADDRESS 0x0000000000005C00

#define FONT_WIDTH       8
#define FONT_HEIGHT      15
#define FONT_CELL_HEIGHT 16
#define FONT_SCALE       2

#define TEXT_MARGIN           32
#define TEXT_MARGINS_PER_AXIS 2

#define BLACK                    0x000000
#define WHITE                    0xFFFFFF
#define DEFAULT_FONT_COLOR       WHITE
#define DEFAULT_BACKGROUND_COLOR BLACK
#define BLACK_PIXEL_BYTE         0x00

#define BITS_PER_BYTE        8
#define BYTE_MASK            0xFF
#define BLUE_BYTE            0
#define GREEN_BYTE           1
#define RED_BYTE             2
#define RESERVED_BYTE        3
#define RESERVED_BYTE_VALUE  0x00

#define TAB_WIDTH                 4
#define FIRST_PRINTABLE_CHARACTER ' '

#define HEX_DIGITS           "0123456789ABCDEF"
#define HEX_DIGITS_IN_UINT64 16
#define BITS_PER_HEX_DIGIT   4
#define HEX_DIGIT_MASK       0xF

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

static const VBEInfoPtr vbeModeInfo = (VBEInfoPtr)VBE_MODE_INFO_ADDRESS;

static TextCursor cursor;

static const uint64_t charWidth  = FONT_WIDTH       * FONT_SCALE;
static const uint64_t charHeight = FONT_CELL_HEIGHT * FONT_SCALE;

static uint32_t fontColor       = DEFAULT_FONT_COLOR;
static uint32_t backgroundColor = DEFAULT_BACKGROUND_COLOR;

static uint8_t *vdFramebuffer(void) {
    return (uint8_t *)(uintptr_t)vbeModeInfo->framebuffer;
}

static uint64_t vdBytesPerPixel(void) {
    return (uint64_t)(vbeModeInfo->bpp / BITS_PER_BYTE);
}

static uint64_t vdPitch(void) {
    return (uint64_t)vbeModeInfo->pitch;
}

static uint64_t vdScreenWidth(void) {
    return (uint64_t)vbeModeInfo->width;
}

static uint64_t vdScreenHeight(void) {
    return (uint64_t)vbeModeInfo->height;
}

static int vdIsInsideScreen(uint64_t x, uint64_t y) {
    return (x < vdScreenWidth() && y < vdScreenHeight());
}

static uint64_t vdTextColumns(void) {
    return (vdScreenWidth() - TEXT_MARGINS_PER_AXIS * TEXT_MARGIN) / charWidth;
}

static uint64_t vdTextRows(void) {
    return (vdScreenHeight() - TEXT_MARGINS_PER_AXIS * TEXT_MARGIN) / charHeight;
}

static void vdResetCursor(void) {
    cursor = textCursor_create(vdTextColumns(), vdTextRows());
}

static TextCursor *vdCursor(void) {
    if (cursor.columns == 0)
        vdResetCursor();
    return &cursor;
}

static uint64_t vdCellX(uint64_t column) {
    return TEXT_MARGIN + column * charWidth;
}

static uint64_t vdCellY(uint64_t row) {
    return TEXT_MARGIN + row * charHeight;
}

static uint8_t vdColorByte(uint32_t color, uint64_t byteIndex) {
    return (uint8_t)((color >> (byteIndex * BITS_PER_BYTE)) & BYTE_MASK);
}

static void vdWritePixelBytes(uint8_t *pixel, uint64_t bytesPerPixel, uint32_t color) {
    pixel[BLUE_BYTE] = vdColorByte(color, BLUE_BYTE);
    if (bytesPerPixel > GREEN_BYTE) pixel[GREEN_BYTE] = vdColorByte(color, GREEN_BYTE);
    if (bytesPerPixel > RED_BYTE) pixel[RED_BYTE] = vdColorByte(color, RED_BYTE);
    if (bytesPerPixel > RESERVED_BYTE) pixel[RESERVED_BYTE] = RESERVED_BYTE_VALUE;
}

void vdPutPixel(uint32_t color, uint64_t x, uint64_t y) {
    if (!vdIsInsideScreen(x, y))
        return;

    uint64_t bytesPerPixel = vdBytesPerPixel();
    uint64_t offset        = y * vdPitch() + x * bytesPerPixel;

    vdWritePixelBytes(vdFramebuffer() + offset, bytesPerPixel, color);
}

void vdClear(void) {
    uint8_t  *fb    = vdFramebuffer();
    uint64_t  total = vdScreenHeight() * vdPitch();

    if (backgroundColor == BLACK) {
        memset(fb, BLACK_PIXEL_BYTE, total);
    } else {
        for (uint64_t y = 0; y < vdScreenHeight(); y++)
            for (uint64_t x = 0; x < vdScreenWidth(); x++)
                vdPutPixel(backgroundColor, x, y);
    }

    vdResetCursor();
}

void vdChangeFontColor(uint32_t color)  { fontColor       = color; }
void vdChangeBackgColor(uint32_t color) { backgroundColor = color; }

static const unsigned char *vdGetGlyph(unsigned char c) {
    return modernDos_bmp[c];
}

static void vdDrawGlyphAt(const unsigned char *glyph, uint32_t color, uint64_t x, uint64_t y) {
    for (uint64_t row = 0; row < FONT_HEIGHT; row++) {
        unsigned char rowData = glyph[row];
        for (uint64_t col = 0; col < FONT_WIDTH; col++) {
            uint32_t px = (rowData & (1 << col)) ? color : backgroundColor;
            for (uint64_t dy = 0; dy < FONT_SCALE; dy++)
                for (uint64_t dx = 0; dx < FONT_SCALE; dx++)
                    vdPutPixel(px, x + col * FONT_SCALE + dx, y + row * FONT_SCALE + dy);
        }
    }
}

static void vdFillWithBackground(uint8_t *start, uint64_t bytes) {
    if (backgroundColor == BLACK) {
        memset(start, BLACK_PIXEL_BYTE, bytes);
        return;
    }

    uint64_t bytesPerPixel = vdBytesPerPixel();
    for (uint64_t i = 0; i < bytes; i += bytesPerPixel)
        vdWritePixelBytes(start + i, bytesPerPixel, backgroundColor);
}

static void vdScrollUp(void) {
    uint64_t  pitch     = vdPitch();
    uint8_t  *textTop   = vdFramebuffer() + TEXT_MARGIN * pitch;
    uint64_t  rowBytes  = charHeight * pitch;
    uint64_t  textBytes = vdTextRows() * rowBytes;
    uint64_t  toMove    = textBytes - rowBytes;

    memcpy(textTop, textTop + rowBytes, toMove);
    vdFillWithBackground(textTop + toMove, rowBytes);
}

static void vdApplyLineBreak(LineBreak lineBreak) {
    if (lineBreak == SCROLLS_ONE_ROW)
        vdScrollUp();
}

static void vdNewLine(void) {
    vdApplyLineBreak(textCursor_newLine(vdCursor()));
}

static void vdClearCharCell(uint64_t x, uint64_t y) {
    for (uint64_t row = 0; row < charHeight; row++)
        for (uint64_t col = 0; col < charWidth; col++)
            vdPutPixel(backgroundColor, x + col, y + row);
}

void vdDelete(void) {
    if (!textCursor_moveBack(vdCursor()))
        return;

    vdClearCharCell(vdCellX(cursor.column), vdCellY(cursor.row));
}

int vdPutChar(unsigned char c) {
    if (c == '\n') { vdNewLine(); return 1; }
    if (c == '\r') { textCursor_returnToLineStart(vdCursor()); return 1; }
    if (c == '\b') { vdDelete(); return -1; }
    if (c == '\t') {
        for (int i = 0; i < TAB_WIDTH; i++) vdPutChar(' ');
        return TAB_WIDTH;
    }
    if (c < FIRST_PRINTABLE_CHARACTER) return 0;

    vdApplyLineBreak(textCursor_makeRoomForGlyph(vdCursor()));

    vdDrawGlyphAt(vdGetGlyph(c), fontColor, vdCellX(cursor.column), vdCellY(cursor.row));
    textCursor_advance(vdCursor());
    return 1;
}

int vdPrint(const char *str) {
    if (!str) return 0;
    int count = 0;
    while (*str) {
        if (vdPutChar((unsigned char)*str++) > 0)
            count++;
    }
    return count;
}

void vdPrintHex(uint64_t value) {
    for (int digit = HEX_DIGITS_IN_UINT64 - 1; digit >= 0; digit--)
        vdPutChar(HEX_DIGITS[(value >> (digit * BITS_PER_HEX_DIGIT)) & HEX_DIGIT_MASK]);
}
