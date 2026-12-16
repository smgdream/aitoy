#include <stdio.h>
#include "libody.h"
#include "webget.h"

int ody_fetch_index(Odyconf *conf, const char *website)
{
	char tmpstr[SIZE_4K + 1];

	sprintf(tmpstr, "%s/index.dat", website);
	remove(ocfg_data_file(conf));
	return ody_web_get(tmpstr, ocfg_data_file(conf));
}

void ody_cache_clean(Odyconf *conf)
{
	remove(ocfg_data_file(conf));
	return;
}
