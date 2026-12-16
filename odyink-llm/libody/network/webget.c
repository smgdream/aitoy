#include <stdio.h>
#include <stdlib.h>
#include "libody.h"
#include "webget.h"

int ody_web_get(const char *url, const char *fpath)
{
	char tmpstr[SIZE_4K + 1];
	int status;

	sprintf(tmpstr, "wget -q -t 3 -O \"%s\" \"%s\"", fpath, url);
	status = system(tmpstr);
	if (status) {
		remove(fpath);
	}
	return status;
}
