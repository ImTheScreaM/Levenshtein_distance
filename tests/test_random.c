#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/edit_distance.h"

static void rnd(char* s, int maxlen, int alpha)
{
	int n = rand() % (maxlen + 1);
	for(int i = 0; i < n; i++) s[i] = 'a' + rand() % alpha;
	s[n] = 0;
}
int main(void)
{
	char a[80], b[200]; int bad = 0;
	srand(1);
	for(int t = 0; t < 200000; t++) {
		rnd(a, (t % 3 == 0) ? 64 : 12, 2 + t % 5); rnd(b, (t % 2) ? 120 : 14, 2 + t % 5);
		uint32_t d1, d2, d3; ed_path_t p;
		ed_levenshtein_distance(a, b, &d1);
		ed_bitparallel_distance(a, b, &d2);
		ed_levenshtein_path(a, b, &p, &d3);
		/* применить путь */
		char out[400]; size_t k = 0; uint32_t cost = 0; size_t ia = 0;
		for(size_t i = 0; i < p.count; i++) {
			ed_step_t s = p.items[i];
			if(s.op == ED_OP_KEEP) { out[k++] = s.to; ia++; }
			else if(s.op == ED_OP_REPLACE) { out[k++] = s.to; ia++; cost++; }
			else if(s.op == ED_OP_DELETE) { ia++; cost++; }
			else { out[k++] = s.to; cost++; }
		}
		out[k] = 0;
		if(d1 != d2 || d1 != d3 || cost != d1 || strcmp(out, b) || ia != strlen(a)) {
			if(bad++ < 5) printf("BAD '%s' '%s' %u %u %u cost %u out '%s'\n", a, b, d1, d2, d3, cost, out);
		}
		ed_path_free(&p);
	}
	uint32_t d;
	char x[65]; memset(x, 'a', 64); x[64] = 0;
	ed_bitparallel_distance(x, "", &d); printf("64 vs empty: %u\n", d);
	ed_bitparallel_distance("", "abc", &d); printf("empty vs abc: %u\n", d);
	printf("bad=%d status65=%d\n", bad, ed_bitparallel_distance("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", "a", &d));
	return bad != 0;
}
