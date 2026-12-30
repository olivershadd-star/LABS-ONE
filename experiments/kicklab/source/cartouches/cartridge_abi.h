/* SPDX-License-Identifier: AGPL-3.0-or-later
 * LABS ONE cartridges. A cartridge is a shared library that holds the real
 * engine of a machine. Only C types cross this line: the library keeps its own
 * JUCE and its own names, and two cartridges never meet.
 *
 * Append only. Text is UTF-8. */
#ifndef LABS_CARTRIDGE_ABI_H
#define LABS_CARTRIDGE_ABI_H
#ifdef __cplusplus
extern "C" {
#endif

#define LABS_CARTRIDGE_ABI 1
#define LABS_PAGE_KNOBS 8

enum { LABS_INSTRUMENT = 0, LABS_EFFECT = 1 };

typedef struct LabsProduct {
    const char* id;     /* written in projects: never changes */
    const char* name;
    const char* family; /* shelf or role */
    const char* text;   /* what it is good for, a few words */
    int kind;
} LabsProduct;

typedef struct LabsParameter {
    char id[96];
    char name[96];
    int steps;     /* 0: continuous. Otherwise the number of values. */
    float initial; /* 0..1 */
} LabsParameter;

/* Pages are grouped in sections: the source, then the bricks of a rack. */
typedef struct LabsPage {
    char section[64];
    char name[64];
    int sectionIndex;
    int picture; /* LABS_PICTURE_... */
    int parameters[LABS_PAGE_KNOBS]; /* -1: nothing under this knob */
    char labels[LABS_PAGE_KNOBS][32];
} LabsPage;
enum {
    LABS_PICTURE_WAVE,
    LABS_PICTURE_ENVELOPE,
    LABS_PICTURE_FILTER,
    LABS_PICTURE_LFO,
    LABS_PICTURE_GRAIN,
    LABS_PICTURE_DELAY,
    LABS_PICTURE_SPACE,
    LABS_PICTURE_DRIVE,
    LABS_PICTURE_MACRO,
    LABS_PICTURE_EQ
};

typedef struct LabsSound {
    char name[96];
    char family[64];
} LabsSound;

/* Velocity 0 releases the note; note -1 stops every note. Note -2 is the pitch
 * wheel (velocity 0 to 16383) and note -3 the modulation wheel (0 to 127). */
typedef struct LabsNote {
    int frame, note, velocity;
} LabsNote;

typedef struct LabsClock {
    double tempo, quarters;
    int playing;
} LabsClock;

/* `create`, `destroy`, `load`, `save`, `restore`, `brick` and the queries are
 * called by one thread at a time, never the audio thread. `process` and `set`
 * are called by the audio thread. */
typedef struct LabsCartridge {
    int abi;
    int (*products)(void);
    const LabsProduct* (*product)(int index);
    void* (*create)(int product, double rate, int block);
    void (*destroy)(void* self);

    int (*parameters)(void* self);
    int (*parameter)(void* self, int index, LabsParameter* out);
    float (*get)(void* self, int index);
    void (*set)(void* self, int index, float value);
    void (*text)(void* self, int index, float value, char* out, int capacity);

    /* Changes when the pages do, for example after another brick is placed. */
    int (*layout)(void* self);
    int (*pages)(void* self);
    int (*page)(void* self, int index, LabsPage* out);

    int (*sounds)(void* self);
    int (*sound)(void* self, int index, LabsSound* out);
    int (*load)(void* self, int index);

    /* Bricks that can be put in the rack of the machine; 0 without a rack. */
    int (*bricks)(void* self);
    int (*brick)(void* self, int index, LabsSound* out);
    /* Puts a brick (index, or -1 to remove) in a section >= 1; way -1 or 1 moves it. */
    int (*place)(void* self, int section, int index);
    int (*move)(void* self, int section, int way);

    /* Stereo, interleaved, in place. An instrument replaces the silence it gets. */
    void (*process)(void* self, float* audio, int frames, const LabsNote* notes, int count,
                    const LabsClock* clock);

    /* Returns the size; copies it when the capacity is large enough. */
    int (*save)(void* self, char* out, int capacity);
    int (*restore)(void* self, const char* data, int size);
    /* Before the program ends, with no instance left. */
    void (*finish)(void);
} LabsCartridge;

typedef const LabsCartridge* (*LabsCartridgeEntry)(void);
/* The only exported name: const LabsCartridge* labs_cartridge(void) */

#ifdef __cplusplus
}
#endif
#endif
