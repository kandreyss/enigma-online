#include "command.h"
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#include "config.h"

/* Разбить строку на токены по пробелам (in-place, макс. max_tok токенов) */
static int tokenize(char *s, char **tok, int max_tok) {
    int n = 0;
    while (*s && n < max_tok) {
        while (*s == ' ') s++;
        if (!*s) break;
        tok[n++] = s;
        while (*s && *s != ' ') s++;
        if (*s) *s++ = '\0';
    }
    return n;
}

int cmd_execute(Enigma *e, const char *cmd_in, char *out_buf, size_t out_size) {
    /* Работаем на копии — tokenize портит строку */
    static char buf[MAX_CMD_LEN];
    strncpy(buf, cmd_in, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';

    /* Привести к верхнему регистру только первое слово (имя команды),
       остальное — как есть, encode может быть в любом регистре  */
    for (int i = 0; buf[i] && buf[i] != ' '; i++)
        buf[i] = toupper((unsigned char)buf[i]);

    char *tok[16];
    int n = tokenize(buf, tok, 16);
    if (n == 0) {
        snprintf(out_buf, out_size, "error: empty command");
        return -1;
    }

    /* ---- encode TEXT ---- */
    if (strcmp(tok[0], "ENCODE") == 0) {
        if (n < 2) {
            snprintf(out_buf, out_size, "error: encode needs text");
            return -1;
        }
        const char *text = cmd_in + 7; /* skip "encode " */
        while (*text == ' ') text++;
        enigma_encode_string(e, text, out_buf, out_size);
        return 0;
    }

    /* ---- rotor SLOT NAME RING POS ---- */
    if (strcmp(tok[0], "ROTOR") == 0) {
        if (n < 5) {
            snprintf(out_buf, out_size, "error: rotor SLOT NAME RING POS");
            return -1;
        }
        int slot = atoi(tok[1]);
        int ring = atoi(tok[3]);
        int pos  = toupper((unsigned char)tok[4][0]) - 'A';
        if (enigma_set_rotor(e, slot, tok[2], ring, pos) != 0) {
            snprintf(out_buf, out_size, "error: unknown rotor '%s'", tok[2]);
            return -1;
        }
        snprintf(out_buf, out_size, "ok: rotor[%d]=%s ring=%d pos=%c",
                 slot, tok[2], ring, 'A' + pos);
        return 0;
    }

    /* ---- reflector NAME ---- */
    if (strcmp(tok[0], "REFLECTOR") == 0 || strcmp(tok[0], "REF") == 0) {
        if (n < 2) {
            snprintf(out_buf, out_size, "error: ref NAME (A, B, C or UKW-B)");
            return -1;
        }
        if (enigma_set_reflector(e, tok[1]) != 0) {
            snprintf(out_buf, out_size, "error: unknown reflector '%s'", tok[1]);
            return -1;
        }
        snprintf(out_buf, out_size, "ok: reflector set to %s", e->reflector.name);
        return 0;
    }

    /* ---- pos ABC ---- */
    if (strcmp(tok[0], "POS") == 0) {
        if (n < 2 || strlen(tok[1]) < 3) {
            snprintf(out_buf, out_size, "error: pos ABC");
            return -1;
        }
        enigma_set_positions(e, tok[1]);
        snprintf(out_buf, out_size, "ok: pos %c%c%c",
                 'A' + e->rotors[0].position,
                 'A' + e->rotors[1].position,
                 'A' + e->rotors[2].position);
        return 0;
    }

    /* ---- rings N N N ---- */
    if (strcmp(tok[0], "RINGS") == 0) {
        if (n < 4) {
            snprintf(out_buf, out_size, "error: rings N N N");
            return -1;
        }
        enigma_set_rings(e, atoi(tok[1]), atoi(tok[2]), atoi(tok[3]));
        snprintf(out_buf, out_size, "ok: rings %s %s %s", tok[1], tok[2], tok[3]);
        return 0;
    }

    /* ---- plug AB CD EF ---- */
    if (strcmp(tok[0], "PLUG") == 0) {
        const char *pairs = (n > 1) ? (cmd_in + 5) : "";
        while (*pairs == ' ') pairs++;
        if (enigma_set_plugboard(e, pairs) != 0) {
            snprintf(out_buf, out_size, "error: invalid plug pairs");
            return -1;
        }
        snprintf(out_buf, out_size, "ok: plugboard updated");
        return 0;
    }

    /* ---- state ---- */
    if (strcmp(tok[0], "STATE") == 0) {
        snprintf(out_buf, out_size, "ok: state synced");
        return 0;
    }

    /* ---- reset ---- */
    if (strcmp(tok[0], "RESET") == 0) {
        enigma_init(e);
        snprintf(out_buf, out_size, "ok: reset");
        return 0;
    }

    snprintf(out_buf, out_size, "error: unknown command '%s'", tok[0]);
    return -1;
}