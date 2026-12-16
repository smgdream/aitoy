#include "libody.h"

void ody_log_event(Odyconf *conf, const char *event)
{
	char tmpstr[SIZE_BIG + 1];

	sprintf(tmpstr, "%s+08:00\t%s\n", timestr(UTC), event);
	faddout(ocfg_log(conf), tmpstr);
	return;
}
