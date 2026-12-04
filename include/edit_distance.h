#ifndef EDIT_DISTANCE_H
#define EDIT_DISTANCE_H

#include <stddef.h>
#include <stdint.h>


/* Коды возврата функций библиотеки */
typedef enum {
	ED_OK = 0,
	ED_ERR_NULL_ARG,
	ED_ERR_MALLOC,
	ED_ERR_TOO_LONG
} ed_status_t;

/* Элементарные операции редактирования */
typedef enum {
	ED_OP_KEEP = 0,
	ED_OP_REPLACE,
	ED_OP_DELETE,
	ED_OP_INSERT
} ed_op_t;

/* Один шаг предписания */
typedef struct {
	ed_op_t op;
	char from;
	char to;
} ed_step_t;

/* Последовательность шагов */
typedef struct {
	ed_step_t* items;
	size_t count;
} ed_path_t;

#define ED_MAX_PATTERN 64

ed_status_t ed_levenshtein_distance(const char* str1, const char* str2,
                                    uint32_t* distance);
ed_status_t ed_levenshtein_path(const char* str1, const char* str2,
                                ed_path_t* path, uint32_t* distance);
ed_status_t ed_bitparallel_distance(const char* str1, const char* str2,
                                    uint32_t* distance);
void ed_path_free(ed_path_t* path);
const char* ed_status_message(ed_status_t status);

#endif
