#include "../include/edit_distance.h"
#include "../include/ed_common.h"

/* Размер строки */
size_t ed_length_str(const char* str)
{
	const char* ptr = str;
	while(*ptr) {
		++ptr;
	}
	return (size_t)(ptr - str);
}

/* 0 - символы совпадают, 1 - различаются */
uint8_t ed_char_differ(char litteral_1, char litteral_2)
{
	return litteral_1 == litteral_2 ? 0 : 1;
}

/* Реализация статуса */
const char* ed_status_message(ed_status_t status)
{
	const char* msg = "Неизвестная ошибка!";
	switch(status) {
		case ED_OK:           msg = "Все хорошо!";                         break;
		case ED_ERR_NULL_ARG: msg = "Строка не была инициализирована!";    break;
		case ED_ERR_MALLOC:   msg = "Ошибка в выделении памяти!";          break;
		case ED_ERR_TOO_LONG: msg = "Строка длиннее 64 символов!";         break;
	}
	return msg;
}
