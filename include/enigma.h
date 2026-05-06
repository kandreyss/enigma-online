#ifndef ENIGMA_ENIGMA_H
#define ENIGMA_ENIGMA_H

/*
 * enigma.h — машина Энигма, порт для ESP8266 / Arduino
 * Без динамической памяти, без stdio — только чистая логика.
 */

#include <Arduino.h>

#define ALPHA_SIZE 26

typedef struct {
    int  forward[ALPHA_SIZE];
    int  backward[ALPHA_SIZE];
    int  notch[ALPHA_SIZE];
    int  position;
    int  ring;
    char name[8];
} Rotor;

typedef struct {
    int  wiring[ALPHA_SIZE];
    char name[8];
} Reflector;

typedef struct {
    int  pairs[ALPHA_SIZE];
} Plugboard;

typedef struct {
    Rotor     rotors[3];   /* 0=L 1=M 2=R */
    Reflector reflector;
    Plugboard plugboard;
    int       last_command_id;
} Enigma;

/* --- API --- */
void enigma_init (Enigma *e);
int  enigma_set_rotor (Enigma *e, int slot, const char *name, int ring, int pos);
int  enigma_set_reflector (Enigma *e, const char *name);
int  enigma_set_plugboard (Enigma *e, const char *pairs);
void enigma_set_positions (Enigma *e, const char *pos3);
void enigma_set_rings (Enigma *e, int r0, int r1, int r2);
int  enigma_encode_char (Enigma *e, char c);
void enigma_encode_string (Enigma *e, const char *in, char *out, size_t out_size);
void enigma_state_json (const Enigma *e, char *buf, size_t buf_size);

#endif //ENIGMA_ENIGMA_H