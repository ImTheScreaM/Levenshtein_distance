#include <string.h>
#include "../include/edit_distance.h"
#include "../include/ed_common.h"

#define ALPHABET 256

/* Битовый алгоритм Майерса (в формулировке Хюрё) для расстояния
  Левенштейна. Образец str1 (до 64 символов) кодируется битовыми масками,
  текст str2 просматривается посимвольно. */
ed_status_t ed_bitparallel_distance(const char* str1, const char* str2,
                                    uint32_t* distance)
{
	ed_status_t status = ED_OK;
	size_t m = 0;
	size_t n = 0;

	if(str1 == NULL || str2 == NULL || distance == NULL) {
		status = ED_ERR_NULL_ARG;
	} else {
		m = ed_length_str(str1);
		n = ed_length_str(str2);
		if(m > ED_MAX_PATTERN) {
			status = ED_ERR_TOO_LONG;
		}
	}

	if(status == ED_OK) {
		if(m == 0) {
			*distance = (uint32_t)n;
		} else {
			uint64_t peq[ALPHABET];
			memset(peq, 0, sizeof(peq));
			for(size_t i = 0; i < m; i++) {
				peq[(unsigned char)str1[i]] |= (uint64_t)1 << i;
			}

			const uint64_t high = (uint64_t)1 << (m - 1);
			uint64_t pv = (m == 64) ? ~(uint64_t)0
			                        : (((uint64_t)1 << m) - 1);
			uint64_t mv = 0;
			uint32_t score = (uint32_t)m;

			for(size_t j = 0; j < n; j++) {
				uint64_t eq = peq[(unsigned char)str2[j]];
				uint64_t xv = eq | mv;
				uint64_t xh = (((eq & pv) + pv) ^ pv) | eq;
				uint64_t ph = mv | ~(xh | pv);
				uint64_t mh = pv & xh;

				if(ph & high) {
					score++;
				} else if(mh & high) {
					score--;
				}
				ph = (ph << 1) | 1;
				mh = mh << 1;
				pv = mh | ~(xv | ph);
				mv = ph & xv;
			}
			*distance = score;
		}
	}
	return status;
}
