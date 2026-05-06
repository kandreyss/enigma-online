#ifndef ENIGMA_COMMAND_H
#define ENIGMA_COMMAND_H

#include "enigma.h"

/*
 * Разбирает текстовую команду и применяет её к машине.
 * Записывает результат в out_buf (для encode) или статусное сообщение.
 * Возвращает: 0 = успех, -1 = ошибка
 */

int cmd_execute(Enigma *e, const char *cmd, char *out_buf, size_t out_size);


#endif //ENIGMA_COMMAND_H