#include "enigma.h"
#include <string.h>
#include <ctype.h>

/* ---- исторические данные ---- */

typedef struct { const char *name; const char *wiring; const char *notch; } RotorDef;

static const RotorDef ROTOR_DEFS[] = {
    { "I",   "EKMFLGDQVZNTOWYHXUSPAIBRCJ", "Q" },
    { "II",  "AJDKSIRUXBLHWTMCQGZNPYFVOE", "E" },
    { "III", "BDFHJLCPRTXVZNYEIWGAKMUSQO", "V" },
    { "IV",  "ESOVPZJAYQUIRHXLNFTGKDCMWB", "J" },
    { "V",   "VZBRGITYUPSDNHLXAWMJQOFECK", "Z" },
};

typedef struct { const char *name; const char *wiring; } ReflectorDef;

static const ReflectorDef REFLECTOR_DEFS[] = {
    { "UKW-A", "EJMZALYXVBWFCRQUONTSPIKHGD" },
    { "UKW-B", "YRUHQSLDPXNGOKMIEBFZCWVJAT" },
    { "UKW-C", "FVPJIAOYEDRZXWGCTKUQSBNMHL" }
};

static inline int ctoi(char c) { return toupper((unsigned char)c) - 'A'; }

static void build_rotor(Rotor *r, const RotorDef *def) {
    strncpy(r->name, def->name, sizeof(r->name) - 1);
    r->name[sizeof(r->name) - 1] = '\0';
    memset(r->notch, 0, sizeof(r->notch));
    for (int i = 0; i < ALPHA_SIZE; i++) {
        r->forward[i] = ctoi(def->wiring[i]);
        r->backward[ctoi(def->wiring[i])] = i;
    }
    for (int i = 0; def->notch[i]; i++)
        r->notch[ctoi(def->notch[i])] = 1;
}

int enigma_set_reflector(Enigma *e, const char *name) {
    int n = sizeof(REFLECTOR_DEFS) / sizeof(REFLECTOR_DEFS[0]);
    for (int i = 0; i < n; i++) {
        /* Поддерживаем полное имя "UKW-B" или просто "B" */
        if (strcmp(REFLECTOR_DEFS[i].name, name) == 0 ||
            (strlen(name) == 1 && name[0] == REFLECTOR_DEFS[i].name[4])) {
            strncpy(e->reflector.name, REFLECTOR_DEFS[i].name, sizeof(e->reflector.name) - 1);
            e->reflector.name[sizeof(e->reflector.name) - 1] = '\0';
            for (int j = 0; j < ALPHA_SIZE; j++) {
                e->reflector.wiring[j] = ctoi(REFLECTOR_DEFS[i].wiring[j]);
            }
            return 0;
        }
    }
    return -1;
}

void enigma_init(Enigma *e) {
    memset(e, 0, sizeof(Enigma));
    build_rotor(&e->rotors[0], &ROTOR_DEFS[0]);
    build_rotor(&e->rotors[1], &ROTOR_DEFS[1]);
    build_rotor(&e->rotors[2], &ROTOR_DEFS[2]);
    enigma_set_reflector(e, "UKW-B"); /* По умолчанию UKW-B */
    for (int i = 0; i < ALPHA_SIZE; i++) {
        e->plugboard.pairs[i]  = i;
    }
    e->last_command_id = -1;
}

int enigma_set_rotor(Enigma *e, int slot, const char *name, int ring, int pos) {
    if (slot < 0 || slot > 2) return -1;
    int n = sizeof(ROTOR_DEFS) / sizeof(ROTOR_DEFS[0]);
    for (int i = 0; i < n; i++) {
        if (strcmp(ROTOR_DEFS[i].name, name) == 0) {
            build_rotor(&e->rotors[slot], &ROTOR_DEFS[i]);
            e->rotors[slot].ring     = (ring - 1 + ALPHA_SIZE) % ALPHA_SIZE;
            e->rotors[slot].position = pos % ALPHA_SIZE;
            return 0;
        }
    }
    return -1;
}

int enigma_set_plugboard(Enigma *e, const char *pairs) {
    for (int i = 0; i < ALPHA_SIZE; i++) e->plugboard.pairs[i] = i;
    if (!pairs || !*pairs) return 0;
    const char *p = pairs;
    while (*p) {
        while (*p == ' ') p++;
        if (!*p) break;
        char a = toupper((unsigned char)*p++);
        char b = toupper((unsigned char)*p++);
        if (a < 'A' || a > 'Z' || b < 'A' || b > 'Z') return -1;
        int ia = ctoi(a), ib = ctoi(b);
        if (e->plugboard.pairs[ia] != ia || e->plugboard.pairs[ib] != ib) return -1;
        e->plugboard.pairs[ia] = ib;
        e->plugboard.pairs[ib] = ia;
    }
    return 0;
}

void enigma_set_positions(Enigma *e, const char *pos3) {
    for (int i = 0; i < 3 && pos3[i]; i++) {
        char c = toupper((unsigned char)pos3[i]);
        if (c >= 'A' && c <= 'Z') e->rotors[i].position = c - 'A';
    }
}

void enigma_set_rings(Enigma *e, int r0, int r1, int r2) {
    e->rotors[0].ring = (r0 - 1 + ALPHA_SIZE) % ALPHA_SIZE;
    e->rotors[1].ring = (r1 - 1 + ALPHA_SIZE) % ALPHA_SIZE;
    e->rotors[2].ring = (r2 - 1 + ALPHA_SIZE) % ALPHA_SIZE;
}

static void step_rotors(Enigma *e) {
    Rotor *L = &e->rotors[0];
    Rotor *M = &e->rotors[1];
    Rotor *R = &e->rotors[2];
    int m_notch = M->notch[M->position];
    int r_notch = R->notch[R->position];
    if (m_notch) {
        L->position = (L->position + 1) % ALPHA_SIZE;
        M->position = (M->position + 1) % ALPHA_SIZE;
    } else if (r_notch) {
        M->position = (M->position + 1) % ALPHA_SIZE;
    }
    R->position = (R->position + 1) % ALPHA_SIZE;
}

static int rotor_fwd(const Rotor *r, int c) {
    int off = (r->position - r->ring + ALPHA_SIZE) % ALPHA_SIZE;
    return (r->forward[(c + off) % ALPHA_SIZE] - off + ALPHA_SIZE) % ALPHA_SIZE;
}

static int rotor_bwd(const Rotor *r, int c) {
    int off = (r->position - r->ring + ALPHA_SIZE) % ALPHA_SIZE;
    return (r->backward[(c + off) % ALPHA_SIZE] - off + ALPHA_SIZE) % ALPHA_SIZE;
}

int enigma_encode_char(Enigma *e, char c) {
    c = toupper((unsigned char)c);
    if (c < 'A' || c > 'Z') return -1;
    int s = c - 'A';
    step_rotors(e);
    s = e->plugboard.pairs[s];
    s = rotor_fwd(&e->rotors[2], s);
    s = rotor_fwd(&e->rotors[1], s);
    s = rotor_fwd(&e->rotors[0], s);
    s = e->reflector.wiring[s];
    s = rotor_bwd(&e->rotors[0], s);
    s = rotor_bwd(&e->rotors[1], s);
    s = rotor_bwd(&e->rotors[2], s);
    s = e->plugboard.pairs[s];
    return s;
}

void enigma_encode_string(Enigma *e, const char *in, char *out, size_t out_size) {
    size_t j = 0;
    for (size_t i = 0; in[i] && j < out_size - 1; i++) {
        char c = toupper((unsigned char)in[i]);
        if (c >= 'A' && c <= 'Z') {
            int r = enigma_encode_char(e, c);
            if (r >= 0) out[j++] = 'A' + r;
        } else {
            out[j++] = in[i];
        }
    }
    out[j] = '\0';
}

/* Сериализация состояния в JSON для Firebase */
void enigma_state_json(const Enigma *e, char *buf, size_t buf_size) {
    char plug[64] = "";
    int plen = 0;
    for (int i = 0; i < ALPHA_SIZE; i++) {
        if (e->plugboard.pairs[i] > i) {
            plen += snprintf(plug + plen, sizeof(plug) - plen,
                             "%c%c ", 'A' + i, 'A' + e->plugboard.pairs[i]);
        }
    }
    if (plen > 0 && plug[plen-1] == ' ') plug[plen-1] = '\0';

    snprintf(buf, buf_size,
        "{\"reflector\":\"%s\","
        "\"rotors\":["
            "{\"slot\":\"L\",\"name\":\"%s\",\"pos\":\"%c\",\"ring\":%d},"
            "{\"slot\":\"M\",\"name\":\"%s\",\"pos\":\"%c\",\"ring\":%d},"
            "{\"slot\":\"R\",\"name\":\"%s\",\"pos\":\"%c\",\"ring\":%d}"
        "],"
        "\"plugboard\":\"%s\"}",
        e->reflector.name,
        e->rotors[0].name, 'A' + e->rotors[0].position, e->rotors[0].ring + 1,
        e->rotors[1].name, 'A' + e->rotors[1].position, e->rotors[1].ring + 1,
        e->rotors[2].name, 'A' + e->rotors[2].position, e->rotors[2].ring + 1,
        plug[0] ? plug : "none"
    );
}