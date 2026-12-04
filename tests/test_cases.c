/* Набор фиксированных тестов: известные значения расстояния,
 * граничные случаи и проверка обработки ошибок. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/edit_distance.h"

typedef struct {
	const char* label1;   /* как показывать строку в отчёте */
	const char* label2;
	const char* str1;
	const char* str2;
	uint32_t expected;
} case_t;

/* Применение предписания к str1: должна получиться str2, а число
 * операций (кроме KEEP) должно совпасть с расстоянием */
static int path_is_valid(const char* str1, const char* str2,
                         const ed_path_t* path, uint32_t distance)
{
	char out[512];
	size_t k = 0;
	size_t used = 0;
	uint32_t cost = 0;
	for(size_t i = 0; i < path->count; i++) {
		const ed_step_t* s = &path->items[i];
		if(s->op == ED_OP_KEEP)         { out[k++] = s->to; used++; }
		else if(s->op == ED_OP_REPLACE) { out[k++] = s->to; used++; cost++; }
		else if(s->op == ED_OP_DELETE)  { used++; cost++; }
		else                            { out[k++] = s->to; cost++; }
	}
	out[k] = '\0';
	return strcmp(out, str2) == 0 && used == strlen(str1) && cost == distance;
}

int main(void)
{
	char a64[65], b64[65], a65[66], a100[101];
	memset(a64, 'a', 64);   a64[64] = '\0';
	memset(b64, 'b', 64);   b64[64] = '\0';
	memset(a65, 'a', 65);   a65[65] = '\0';
	memset(a100, 'a', 100); a100[100] = '\0';

	const case_t cases[] = {
		{"\"\"", "\"\"", "", "", 0},
		{"\"\"", "abc", "", "abc", 3},
		{"abc", "\"\"", "abc", "", 3},
		{"abc", "abc", "abc", "abc", 0},
		{"a", "b", "a", "b", 1},
		{"kitten", "sitting", "kitten", "sitting", 3},
		{"saturday", "sunday", "saturday", "sunday", 3},
		{"flaw", "lawn", "flaw", "lawn", 2},
		{"intention", "execution", "intention", "execution", 5},
		{"ab", "ba", "ab", "ba", 2},
		{"book", "back", "book", "back", 2},
		{"abc", "xyz", "abc", "xyz", 3},
		{"Alexey", "Cat", "Alexey", "Cat", 6},
		{"a x64", "b x64", a64, b64, 64},
		{"a x64", "a x100", a64, a100, 36},
	};
	const size_t n = sizeof(cases) / sizeof(cases[0]);
	int failed = 0;

	for(size_t i = 0; i < n; i++) {
		uint32_t dp = 0, bit = 0, dp2 = 0;
		ed_path_t path = {NULL, 0};
		ed_status_t s1 = ed_levenshtein_distance(cases[i].str1, cases[i].str2, &dp);
		ed_status_t s2 = ed_levenshtein_path(cases[i].str1, cases[i].str2, &path, &dp2);
		ed_status_t s3 = ed_bitparallel_distance(cases[i].str1, cases[i].str2, &bit);
		int path_ok = (s2 == ED_OK) && path_is_valid(cases[i].str1, cases[i].str2, &path, dp2);
		int ok = s1 == ED_OK && s2 == ED_OK && s3 == ED_OK
		      && dp == cases[i].expected && dp2 == cases[i].expected
		      && bit == cases[i].expected && path_ok;
		printf("CASE\t%zu\t%s\t%s\t%u\t%u\t%u\t%s\t%s\n", i + 1,
		       cases[i].label1, cases[i].label2, cases[i].expected, dp, bit,
		       path_ok ? "да" : "нет", ok ? "пройден" : "НЕ ПРОЙДЕН");
		ed_path_free(&path);
		failed += !ok;
	}

	/* Ошибочные ситуации */
	uint32_t d = 0;
	ed_path_t p = {NULL, 0};
	struct { const char* what; ed_status_t got; ed_status_t want; } errs[] = {
		{"NULL вместо первой строки (distance)", ed_levenshtein_distance(NULL, "a", &d), ED_ERR_NULL_ARG},
		{"NULL вместо второй строки (distance)", ed_levenshtein_distance("a", NULL, &d), ED_ERR_NULL_ARG},
		{"NULL вместо указателя результата", ed_levenshtein_distance("a", "b", NULL), ED_ERR_NULL_ARG},
		{"NULL вместо path (path)", ed_levenshtein_path("a", "b", NULL, &d), ED_ERR_NULL_ARG},
		{"NULL вместо строки (bitparallel)", ed_bitparallel_distance(NULL, "a", &d), ED_ERR_NULL_ARG},
		{"образец из 65 символов (bitparallel)", ed_bitparallel_distance(a65, "a", &d), ED_ERR_TOO_LONG},
		{"образец из 64 символов (bitparallel)", ed_bitparallel_distance(a64, "a", &d), ED_OK},
	};
	const char* names[] = {"ED_OK", "ED_ERR_NULL_ARG", "ED_ERR_MALLOC", "ED_ERR_TOO_LONG"};
	for(size_t i = 0; i < sizeof(errs) / sizeof(errs[0]); i++) {
		int ok = errs[i].got == errs[i].want;
		printf("ERR\t%zu\t%s\t%s\t%s\t%s\n", i + 1, errs[i].what,
		       names[errs[i].want], names[errs[i].got], ok ? "пройден" : "НЕ ПРОЙДЕН");
		failed += !ok;
	}
	ed_path_free(&p);          /* повторное освобождение пустой структуры безопасно */
	ed_path_free(NULL);
	printf("TOTAL\t%zu\t%d\n", n + sizeof(errs) / sizeof(errs[0]), failed);
	return failed != 0;
}
