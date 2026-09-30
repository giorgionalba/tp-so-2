#include <music.h>
#include <std_lib.h>

// Frecuencias (Hz)
#define REST  0
#define C4    262
#define Cs4   277
#define D4    294
#define Ds4   311
#define E4    330
#define F4    349
#define Fs4   370
#define G4    392
#define Gs4   415
#define A4    440
#define As4   466
#define B4    494

#define C5    523
#define Cs5   554
#define D5    587
#define Ds5   622
#define E5    659
#define F5    698
#define Fs5   740
#define G5    784
#define Gs5   831
#define A5    880
#define As5   932
#define B5    988

#define C6   1047

/* Duraciones en ticks a 18 ticks/s (~120 BPM) */
#define SX    2    /* semicorchea */
#define EE    4    /* corchea */
#define QQ    9    /* negra   */
#define DQQ  13    /* negra c/punto  */

typedef struct { uint32_t freq; uint32_t ticks; } Note;

static const Note theme[] = {
    
    // sound(B4, 100); sound(B5, 100); sound(FS5, 100); sound(DS5, 100);
    {B4, 2}, {B5, 2}, {Fs5, 2}, {Ds5, 2},
    // sound(B5, 80); sound(FS5, 120); sound(DS5, 160);
    {B5, 1}, {Fs5, 2}, {Ds5, 3},

    // sound(C5, 100); sound(C6, 100); sound(G5, 100); sound(E5, 100);
    {C5, 2}, {C6, 2}, {G5, 2}, {E5, 2},
    // sound(C6, 80); sound(G5, 120); sound(E5, 160);
    {C6, 1}, {G5, 2}, {E5, 3},

    // sound(B4, 100); sound(B5, 100); sound(FS5, 100); sound(DS5, 100);
    {B4, 2}, {B5, 2}, {Fs5, 2}, {Ds5, 2},
    // sound(B5, 80); sound(FS5, 120); sound(DS5, 160);
    {B5, 1}, {Fs5, 2}, {Ds5, 3},

    // sound(DS5, 80); sound(E5, 80); sound(F5, 80); sound(FS5, 80);
    {Ds5, 1}, {E5, 1}, {F5, 1}, {Fs5, 1},
    // sound(G5, 80); sound(GS5, 80); sound(A5, 120); sound(B5, 180);
    {G5, 1}, {Gs5, 1}, {A5, 2}, {B5, 3},
    
    {REST, 2} // sound(0,0) equivalent pause before loop
};

static const Note death[] = {
    // sound(C5, 180); sound(B4, 180); sound(AS4, 180); sound(A4, 180); sound(GS4, 180);
    {C5, 3}, {B4, 3}, {As4, 3}, {A4, 3}, {Gs4, 3},
    // sound(G4, 220); sound(FS4, 220); sound(F4, 260); sound(E4, 300); sound(C4, 500);
    {G4, 4}, {Fs4, 4}, {F4, 5}, {E4, 5}, {C4, 9},

    // sound(0, 0);
    {REST, 3}
};


static const Note menu_theme[] = {
    /* Frase 1 */
    {E5, 8}, {B4, 4}, {C5, 4}, {D5, 8}, {C5, 4}, {B4, 4},
    {A4, 8}, {A4, 4}, {C5, 4}, {E5, 8}, {D5, 4}, {C5, 4},
    {B4, 12}, {C5, 4}, {D5, 8}, {E5, 8},
    {C5, 8}, {A4, 8}, {A4, 12}, {REST, 4},
    /* Frase 2 */
    {D5, 12}, {F5, 4}, {A5, 8}, {G5, 4}, {F5, 4},
    {E5, 12}, {C5, 4}, {E5, 8}, {D5, 4}, {C5, 4},
    {B4, 8}, {B4, 4}, {C5, 4}, {D5, 8}, {E5, 8},
    {C5, 8}, {A4, 8}, {A4, 8}, {REST, 4},
};

static const Note win_jingle[] = {
    {C5, 2}, {E5, 2}, {G5, 2}, {C6,  6}, {REST, 2},
    {G5, 2}, {As5,2}, {C6, 12},           {REST, 3},
    {E5, 2}, {G5, 2}, {C6, 2}, {G5,  2}, {C6, 18},
    {REST, 4},
};

#define THEME_LEN      ((int)(sizeof(theme)      / sizeof(theme[0])))
#define DEATH_LEN      ((int)(sizeof(death)      / sizeof(death[0])))
#define MENU_THEME_LEN ((int)(sizeof(menu_theme) / sizeof(menu_theme[0])))
#define WIN_LEN        ((int)(sizeof(win_jingle) / sizeof(win_jingle[0])))


typedef enum { STATE_STOPPED = 0, STATE_THEME, STATE_DEATH, STATE_MENU, STATE_WIN } MusicState;

static MusicState state;
static int        note_index;
static uint64_t   note_start_tick;


void music_start(void) {
    state           = STATE_THEME;
    note_index      = 0;
    note_start_tick = getTicks();
    playSound(theme[0].freq);
}


void music_play_death(void) {
    state           = STATE_DEATH;
    note_index      = 0;
    note_start_tick = getTicks();
    playSound(death[0].freq);
}


void music_update(void) {
    if (state == STATE_STOPPED)
        return;

    uint64_t now = getTicks();

    const Note *song;
    int         len;
    int         loops;

    if (state == STATE_THEME)      { song = theme;       len = THEME_LEN;      loops = 1; }
    else if (state == STATE_MENU)  { song = menu_theme;  len = MENU_THEME_LEN; loops = 1; }
    else if (state == STATE_WIN)   { song = win_jingle;  len = WIN_LEN;        loops = 0; }
    else                           { song = death;       len = DEATH_LEN;      loops = 0; }

    if (now - note_start_tick < song[note_index].ticks)
        return;

    note_index++;

    if (note_index >= len) {
        if (loops) {
            note_index = 0;
        } else {
            state      = STATE_STOPPED;
            note_index = 0;
            playSound(REST);
            return;
        }
    }

    note_start_tick = now;
    playSound(song[note_index].freq);
}

/* ---------------------------------------------------------------
 * music_stop: silencia y resetea todo el estado.
 * Llamar al salir, pausar o antes de lanzar el jingle de muerte.
 * --------------------------------------------------------------- */
void music_stop(void) {
    state           = STATE_STOPPED;
    note_index      = 0;
    note_start_tick = 0;
    playSound(REST);
}

void music_play_win(void) {
    state           = STATE_WIN;
    note_index      = 0;
    note_start_tick = getTicks();
    playSound(win_jingle[0].freq);
}

void music_start_menu(void) {
    state           = STATE_MENU;
    note_index      = 0;
    note_start_tick = getTicks();
    playSound(menu_theme[0].freq);
}

int music_is_stopped(void) {
    return state == STATE_STOPPED;
}
