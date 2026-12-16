#include <stdlib.h>
#include "dcl.h"

void uninstall(void)
{
	ody_uninstall(oconf, CONFIG_PATH"/ody.conf");
	exit(0);
	return;
}
