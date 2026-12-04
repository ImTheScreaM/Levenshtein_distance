#include <stdlib.h>
#include "../include/edit_distance.h"
#include "../include/ed_common.h"

#define IDX(row, col) matrix[(row) * (cols + 1) + (col)]

/* Заполнение матрицы D по формуле Вагнера-Фишера */
static void fill_matrix(uint32_t* matrix, const char* str1, size_t rows,
                        const char* str2, size_t cols)
{
	for(size_t row = 0; row <= rows; row++) {
		IDX(row, 0) = (uint32_t)row;
	}
	for(size_t col = 0; col <= cols; col++) {
		IDX(0, col) = (uint32_t)col;
	}
	for(size_t row = 1; row <= rows; row++) {
		for(size_t col = 1; col <= cols; col++) {
			uint32_t del = IDX(row - 1, col) + 1;
			uint32_t ins = IDX(row, col - 1) + 1;
			uint32_t chg = IDX(row - 1, col - 1)
			             + ed_char_differ(str1[row - 1], str2[col - 1]);
			uint32_t min = del;
			if(ins < min) { min = ins; }
			if(chg < min) { min = chg; }
			IDX(row, col) = min;
		}
	}
}


/* Вычисление расстояния */
ed_status_t ed_levenshtein_distance(const char* str1, const char* str2,
                                    uint32_t* distance)
{
	ed_status_t status = ED_OK;
	uint32_t* matrix = NULL;
	size_t rows = 0;
	size_t cols = 0;

	if(str1 == NULL || str2 == NULL || distance == NULL) {
		status = ED_ERR_NULL_ARG;
	} else {
		rows = ed_length_str(str1);
		cols = ed_length_str(str2);
		matrix = malloc((rows + 1) * (cols + 1) * sizeof(uint32_t));
		if(matrix == NULL) {
			status = ED_ERR_MALLOC;
		}
	}

	if(status == ED_OK) {
		fill_matrix(matrix, str1, rows, str2, cols);
		*distance = IDX(rows, cols);
	}
	free(matrix);
	return status;
}

/* Обратный проход от D(n,m) к D(0,0) */
static size_t backtrack(const uint32_t* matrix, const char* str1, size_t rows,
                        const char* str2, size_t cols, ed_step_t* items)
{
	size_t row = rows;
	size_t col = cols;
	size_t pos = rows + cols;  

	while(row > 0 || col > 0) {
		ed_step_t step = {ED_OP_KEEP, 0, 0};
		if(row > 0 && col > 0 &&
		   IDX(row, col) == IDX(row - 1, col - 1)
		                  + ed_char_differ(str1[row - 1], str2[col - 1])) {
			step.op   = ed_char_differ(str1[row - 1], str2[col - 1])
			          ? ED_OP_REPLACE : ED_OP_KEEP;
			step.from = str1[row - 1];
			step.to   = str2[col - 1];
			row--; col--;
		} else if(row > 0 && IDX(row, col) == IDX(row - 1, col) + 1) {
			step.op   = ED_OP_DELETE;
			step.from = str1[row - 1];
			row--;
		} else {
			step.op = ED_OP_INSERT;
			step.to = str2[col - 1];
			col--;
		}
		items[--pos] = step;
	}
	return pos;
}

/* Получения предписания */
ed_status_t ed_levenshtein_path(const char* str1, const char* str2,
                                ed_path_t* path, uint32_t* distance)
{
	ed_status_t status = ED_OK;
	uint32_t* matrix = NULL;
	ed_step_t* items = NULL;
	size_t rows = 0;
	size_t cols = 0;

	if(str1 == NULL || str2 == NULL || path == NULL) {
		status = ED_ERR_NULL_ARG;
	} else {
		rows = ed_length_str(str1);
		cols = ed_length_str(str2);
		matrix = malloc((rows + 1) * (cols + 1) * sizeof(uint32_t));
		items  = malloc((rows + cols + 1) * sizeof(ed_step_t));
		if(matrix == NULL || items == NULL) {
			status = ED_ERR_MALLOC;
		}
	}

	if(status == ED_OK) {
		fill_matrix(matrix, str1, rows, str2, cols);
		size_t first = backtrack(matrix, str1, rows, str2, cols, items);
		size_t count = rows + cols - first;
		for(size_t i = 0; i < count; i++) {
			items[i] = items[first + i];
		}
		path->items = items;
		path->count = count;
		items = NULL;
		if(distance != NULL) {
			*distance = IDX(rows, cols);
		}
	}
	free(matrix);
	free(items);
	return status;
}

/* Высвобождение памяти пути */
void ed_path_free(ed_path_t* path)
{
	if(path != NULL) {
		free(path->items);
		path->items = NULL;
		path->count = 0;
	}
}
