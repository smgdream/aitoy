#include <stdio.h>
#include <string.h>
#include "dcl.h"

void change_website(void)
{
	char tmpstr[SIZE_BIG + 1];
	int status;

	clear();
	printf("Current website: %s\n\n", ocfg_website(oconf));
	printf("website:");
	getstr(tmpstr, SIZE_BIG + 1);
	if (*tmpstr == '\0')
		return;

	if (!strcmp(tmpstr, "q") || !strcmp(tmpstr, "Q"))
		return;

	status = ody_change_website(oconf, tmpstr, CONFIG_PATH"/ody.conf");
	if (status) {
		clear();
		if (status == 1)
			printf("Network error!\n");
		else
			printf("Website update failed\n");
		gen_sleep(2);
		return;
	}
	return;
}
