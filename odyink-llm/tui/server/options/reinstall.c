#include <stdlib.h>
#include "dcl.h"

void reinstall(void)
{
	install_ody();

	ody_store_reload(oconf, CONFIG_PATH"/ody.conf");

	exit(0);
}
