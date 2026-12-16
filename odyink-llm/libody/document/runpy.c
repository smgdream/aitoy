#include <stdio.h>
#include <stdlib.h>

#define SIZE_BIG 1024

void run_py(const char *fpath)
{
	char tmpstr[SIZE_BIG];
	sprintf(tmpstr, "python3 %s", fpath);
	system(tmpstr);
}
