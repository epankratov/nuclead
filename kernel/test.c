#include <stdint.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "nucled.h"
int main(void)
{
	char s[96];
	uint8_t p[] = {0, 100, 7, 0, 99};
	assert(nucled_format(NULL, 4, s, sizeof(s)) == EIO);
	assert(nucled_format(p, 3, s, sizeof(s)) == EIO);
	assert(nucled_format(p, 4, s, 2) == ENOSPC);
	assert(!nucled_format(p, 5, s, sizeof(s)));
	assert(!strcmp(s, "status=0x00 brightness=100 behavior=7 color=0"));
	p[0] = 0xe2;
	assert(!nucled_format(p, 4, s, sizeof(s)));
	assert(!strcmp(s, "status=0xE2 unavailable"));
	p[0] = 0xe1;
	assert(!nucled_format(p, 4, s, sizeof(s)));
	assert(!strcmp(s, "status=0xE1 invalid-id"));
	uint8_t c[4] = {2};
	assert(!nucled_parse("100,7,7", 7, c));
	assert(c[1]==100 && c[2]==7 && c[3]==7);
	assert(!nucled_parse("0,1,0", 5, c));
	const char *bad[] = {"101,1,1","1,0,1","1,8,1","1,1,8","-1,1,1","1,1,","1,1,1x","1,,2"};
	for (unsigned i=0; i<8; i++) assert(nucled_parse(bad[i], strlen(bad[i]), c)==EINVAL);
	c[0] = 9;
	assert(nucled_parse("1,1,1", 5, c) == EINVAL);
	/* Independent wire values from the NUC7i3BN firmware. */
	for (unsigned id = 1; id <= 2; id++) {
		c[0] = id;
		for (unsigned b = 0; b <= 101; b++)
		    for (unsigned m = 0; m <= 8; m++)
			for (unsigned k = 0; k <= 8; k++) {
				int n = snprintf(s, sizeof(s), "%u,%u,%u", b, m, k);
				int ok = b <= 100 && m >= 1 && m <= 7 &&
				    k <= (id == 1 ? 3 : 7);
				assert(nucled_parse(s, n, c) == (ok ? 0 : EINVAL));
				if (ok)
					assert(c[0] == id && c[1] == b &&
					    c[2] == m && c[3] == k);
			}
	}
	uint8_t r[4]={0}; assert(!nucled_set_status(r,4));
	for (int i=0;i<3;i++){r[i]=0xe4; assert(nucled_set_status(r,4)==EINVAL); r[i]=0;}
	r[0]=0xe2; assert(nucled_set_status(r,4)==ENXIO);
	puts("OK");
}
