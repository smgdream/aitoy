#include <stdio.h>
#include <stdlib.h>
#include "ostype.h"

#define SIZE_BIG 1024

void run_sh(const char *fpath)
{
	char tmpstr[SIZE_BIG];

	if (OSTYPE != WINDOWS) {
		sprintf(tmpstr, "sh %s", fpath);
		system(tmpstr);
		return;
	}
	system(fpath);
	return;
}
