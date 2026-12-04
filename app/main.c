#include <stdio.h>
#include <string.h>
#include "../include/edit_distance.h"

#define MAX_CHARS 256

static ed_status_t read_two_lines(char* str1, size_t size1,
                                  char* str2, size_t size2)
{
	ed_status_t status = ED_OK;

	printf("Введите первую строку: ");
	if(fgets(str1, (int)size1, stdin) == NULL) {
		status = ED_ERR_NULL_ARG;
	} else {
		printf("Введите вторую строку: ");
		if(fgets(str2, (int)size2, stdin) == NULL) {
			status = ED_ERR_NULL_ARG;
		}
	}
	if(status == ED_OK) {
		str1[strcspn(str1, "\n")] = '\0';
		str2[strcspn(str2, "\n")] = '\0';
	}
	return status;
}

static void print_path(const ed_path_t* path)
{
	static const char* names[] = {
		"оставить", "заменить", "удалить", "вставить"
	};
	for(size_t i = 0; i < path->count; i++) {
		const ed_step_t* s = &path->items[i];
		printf("%2zu. %s ", i + 1, names[s->op]);
		if(s->op == ED_OP_KEEP)         { printf("'%c'\n", s->from); }
		else if(s->op == ED_OP_REPLACE) { printf("'%c' -> '%c'\n", s->from, s->to); }
		else if(s->op == ED_OP_DELETE)  { printf("'%c'\n", s->from); }
		else                            { printf("'%c'\n", s->to); }
	}
}

int main(void)
{
	char str1[MAX_CHARS];
	char str2[MAX_CHARS];
	ed_status_t status = read_two_lines(str1, sizeof(str1), str2, sizeof(str2));

	if(status == ED_OK) {
		uint32_t dist_dp = 0;
		uint32_t dist_bit = 0;
		ed_path_t path = {NULL, 0};

		status = ed_levenshtein_path(str1, str2, &path, &dist_dp);
		if(status == ED_OK) {
			printf("Расстояние (динамическое программирование): %u\n", dist_dp);
			print_path(&path);
		}
		ed_path_free(&path);

		ed_status_t bit_status = ed_bitparallel_distance(str1, str2, &dist_bit);
		if(bit_status == ED_OK) {
			printf("Расстояние (битовый алгоритм Майерса): %u\n", dist_bit);
		} else {
			printf("Битовый алгоритм: %s\n", ed_status_message(bit_status));
		}
	}
	if(status != ED_OK) {
		printf("%s\n", ed_status_message(status));
	}
	return status == ED_OK ? 0 : 1;
}
