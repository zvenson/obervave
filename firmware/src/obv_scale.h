/* SPDX-License-Identifier: GPL-3.0-only */
/* OberVave 3.6 – the SCALE page (GLO: GLOBAL → OUTPUT → SCALE), as the VIBE edition's: KEY, SCALE, CHORD, TUNING.
 * CHORD (the user 3.12.2026: "dass es dann immer gleich einen Dreiklang spielt"): every note from the keys or MIDI
 * plays a chord – SCALE / SCALE 7 the triad / seventh chord of the key's scale on it (a note off the scale: the
 * scale's note below), or a fixed shape. The chord goes in as notes struck together, so the arp, REC and a held step
 * take all of it. TUNING (a user's wish: microtonal): the keys' pitches – just, Pythagorean, meantone, Werckmeister
 * III and maqam Rast relative to KEY, or 19 / 24 / 31 equal steps an octave with KEY's middle C octave note where it
 * was (each key one step). Into the engine's tun16[], so everything that plays (the sequencer too) is tuned. */
enum { SC_MAJOR, SC_MINOR, SC_DORIAN, SC_PHRYG, SC_MIXO, SC_HARM, SC_PMAJ, SC_PMIN, SC_BLUES, NSCALE };
static const char *const SC_NAME[NSCALE] = {"MAJOR", "MINOR", "DORIAN", "PHRYGIAN", "MIXOLYD", "HARM MIN", "PENTA MAJ", "PENTA MIN", "BLUES"};
static const uint8_t SC_N[NSCALE] = {7, 7, 7, 7, 7, 7, 5, 5, 6};
static const uint8_t SC_IV[NSCALE][7] = {
    {0, 2, 4, 5, 7, 9, 11}, {0, 2, 3, 5, 7, 8, 10}, {0, 2, 3, 5, 7, 9, 10}, {0, 1, 3, 5, 7, 8, 10},
    {0, 2, 4, 5, 7, 9, 10}, {0, 2, 3, 5, 7, 8, 11}, {0, 2, 4, 7, 9}, {0, 3, 5, 7, 10}, {0, 3, 5, 6, 7, 10},
};
static const char *const SC_NOTE[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

enum { CH_OFF, CH_SCALE, CH_SCALE7, CH_MAJOR, CH_MINOR, CH_SUS4, CH_POWER, NCHORD };
static const char *const CH_NAME[NCHORD] = {"OFF", "SCALE", "SCALE 7", "MAJOR", "MINOR", "SUS4", "POWER"};
static const int8_t CH_IV[NCHORD][3] = {{0}, {0}, {0}, {4, 7, -1}, {3, 7, -1}, {5, 7, -1}, {7, 12, -1}};   /* above the root */

enum { TU_EQUAL, TU_JUST, TU_PYTH, TU_MEAN, TU_WERCK, TU_RAST, TU_EDO19, TU_EDO24, TU_EDO31, NTUNING };
static const char *const TU_NAME[NTUNING] = {"EQUAL", "JUST", "PYTHAG", "MEANTONE", "WERCKM III", "RAST", "19-EDO", "24-EDO", "31-EDO"};
static const int32_t TU_OFF[TU_RAST + 1][12] = {   /* each degree above KEY: the cents off 12-TET, Q16 semitones */
    {0},
    {0, 7688, 2562, 10251, -8969, -1281, -6407, 1281, 8969, -10251, 11532, -7688},   /* 5-limit just: 16/15 9/8 6/5 5/4 .. */
    {0, 8969, 2562, -3844, 5125, -1281, 7687, 1281, -5125, 3844, -2562, 6406},       /* Pythagorean: pure fifths */
    {0, -15697, -4485, 6727, -8969, 2242, -13454, -2242, -17939, -6727, 4485, -11212},   /* 1/4-comma meantone: pure thirds */
    {0, -6406, -5125, -3844, -6406, -1281, -7687, -2562, -5125, -7687, -2562, -5125},  /* Werckmeister III */
    {0, 0, 0, 0, -32768, 0, 0, 0, 0, 0, 0, -32768},   /* maqam Rast: the third and the seventh a quarter tone flat */
};
static const uint8_t TU_EDO[NTUNING] = {0, 0, 0, 0, 0, 0, 19, 24, 31};
#define SC_OK 0x5Cu

static void tun_apply(void)                     /* the settings' TUNING and KEY into the engine's table */
{
    uint32_t t = set.sc_tun % NTUNING, key = set.sc_key % 12u, n;
    int32_t ref = 60 + (int32_t)key;
    for (n = 0; n < 128u; n++) {
        int32_t off = 0;
        if (TU_EDO[t]) {                        /* each key one step of 12/N semitones, KEY's note by middle C stays */
            int32_t d = (int32_t)n - ref;
            off = ref * 65536 + d * (12 * 65536 / (int32_t)TU_EDO[t]) - (int32_t)n * 65536;
        } else off = TU_OFF[t][(n + 12u - key) % 12u];
        tun16[n] = off;
    }
}

/* ---- CHORD: what each key down plays (+1), and how many keys hold each note (two chords can share one) */
static uint8_t ch_of[128][4], ch_cnt[NTRK][128], ch_pt[128];   /* a key's chord notes (+1), each note's holders per track, the key's track */

static uint32_t chord_notes(uint32_t note, uint8_t *out)   /* the chord on note (its root first); returns how many */
{
    uint32_t c = set.sc_chord % NCHORD, k = 0, j;
    if (c == CH_SCALE || c == CH_SCALE7) {      /* stacked thirds of the scale */
        uint32_t s = set.sc_scale % NSCALE, n = SC_N[s], rel = (note + 12u - set.sc_key % 12u) % 12u, d = 0;
        int32_t base = (int32_t)note - (int32_t)rel;   /* KEY in this note's octave */
        while (d + 1u < n && SC_IV[s][d + 1u] <= rel) d++;
        for (j = 0; j < (c == CH_SCALE7 ? 4u : 3u); j++) {
            uint32_t g = d + 2u * j;
            int32_t m = base + 12 * (int32_t)(g / n) + SC_IV[s][g % n];
            if (m >= 0 && m <= 127) out[k++] = (uint8_t)m;
        }
        return k;
    }
    out[k++] = (uint8_t)note;
    for (j = 0; j < 3u && CH_IV[c][j] > 0; j++)
        if (note + (uint32_t)CH_IV[c][j] <= 127u) out[k++] = (uint8_t)(note + (uint32_t)CH_IV[c][j]);
    return k;
}
static void note_in1(uint32_t on, uint32_t note, uint32_t vel, uint32_t part);
/* a note from the keys or MIDI: alone, or its chord. part = the track it began on (kept by its source): the chord's
 * notes let go there, counted per track */
static void note_in(uint32_t on, uint32_t note, uint32_t vel, uint32_t part)
{
    uint32_t j;
    note &= 127u; part %= NTRK;
    if (ch_of[note][0]) {                       /* its chord (as it was struck) lets go – also a new strike of it */
        uint32_t p = ch_pt[note];
        for (j = 0; j < 4u && ch_of[note][j]; j++) {
            uint32_t m = ch_of[note][j] - 1u;
            if (ch_cnt[p][m] && !--ch_cnt[p][m]) note_in1(0, m, 0, p);
            ch_of[note][j] = 0;
        }
        if (!on) return;
    }
    if (!(set.sc_chord % NCHORD)) { note_in1(on, note, vel, part); return; }
    if (on) {
        uint8_t m[4];
        uint32_t n = chord_notes(note, m);
        ch_pt[note] = (uint8_t)part;
        for (j = 0; j < n; j++) {
            ch_of[note][j] = (uint8_t)(m[j] + 1u);
            if (!ch_cnt[part][m[j]]++) note_in1(1, m[j], vel, part);
        }
    } else note_in1(0, note, 0, part);
}
static void chord_clear(void)                   /* all notes off came: forget the chords (their notes are gone) */
{
    memset(ch_cnt, 0, sizeof ch_cnt); memset(ch_of, 0, sizeof ch_of);
}
static void chord_off(void)                     /* CHORD changed or a panic: nothing stays held */
{
    uint32_t n;
    for (n = 0; n < 128u; n++) if (ch_of[n][0]) note_in(0, n, 0, ch_pt[n]);
}
/* (3.8) polyphonic aftertouch on a key from MIDI: its chord's notes (as struck) take it, else the note, on its track */
static void pressure_in(uint32_t note, uint32_t val, uint32_t part)
{
    uint32_t j;
    note &= 127u;
    if (!ch_of[note][0]) { note_event_p(part % NTRK, 2, note, val); return; }
    for (j = 0; j < 4u && ch_of[note][j]; j++) note_event_p(ch_pt[note], 2, ch_of[note][j] - 1u, val);
}

/* the page: KEY, SCALE, CHORD, TUNING – the title says what a key plays now (C MAJOR, the chord on KEY) */
static const char *const SCP_LABEL[4] = {"KEY", "SCALE", "CHORD", "TUNING"};
static void scale_title(char *b)
{
    b[0] = 0; scat(b, SC_NOTE[set.sc_key % 12u]); scat(b, " "); scat(b, SC_NAME[set.sc_scale % NSCALE]);
}
static void scale_turn(uint32_t i, int32_t e)
{
    int32_t d = e > 0 ? 1 : -1;
    if (i == 0) { set.sc_key = (uint8_t)(((int32_t)(set.sc_key % 12u) + 12 + d) % 12); tun_apply(); }
    else if (i == 1) set.sc_scale = (uint8_t)clampi((int32_t)(set.sc_scale % NSCALE) + d, 0, NSCALE - 1);
    else if (i == 2) { chord_off(); set.sc_chord = (uint8_t)clampi((int32_t)(set.sc_chord % NCHORD) + d, 0, NCHORD - 1); }
    else { set.sc_tun = (uint8_t)clampi((int32_t)(set.sc_tun % NTUNING) + d, 0, NTUNING - 1); tun_apply(); }
}
