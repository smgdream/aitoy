#include <stdio.h>
#include "libody.h"
#include "webget.h"

int ody_fetch_document(Odyconf *conf, const char *website, uint32_t id
	, const char *type)
{
	char url[SIZE_4K + 1];
	char fpath[SIZE_4K + 1];

	sprintf(url, "%s/doc/%u.%s", website, id, type);
	sprintf(fpath, "%s/%u.%s", ocfg_doc(conf), id, type);
	remove(fpath);
	return ody_web_get(url, fpath);
}

void ody_cache_remove_document(Odyconf *conf, uint32_t id, const char *type)
{
	char fpath[SIZE_4K + 1];

	sprintf(fpath, "%s/%u.%s", ocfg_doc(conf), id, type);
	remove(fpath);
	return;
}
