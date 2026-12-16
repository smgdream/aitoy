/*
 * odyink server: A Document manager
 * Author: smgdream
 * Version: 0.6.1b
 * Modify date: 2022-07-15 (UTC+8)
 */

#include <stdlib.h>
#include "dcl.h"

Odyconf *oconf = NULL;

static void init_ody();
static void clean_ody();


int main(void)
{
	clear();
	if (OSTYPE)
		cmd_init();
	if (!fexist(CONFIG_PATH"/ody.conf"))
		install_ody();
	init_ody();

	doc_index();

	clean_ody();
	return 0;
}


static void init_ody(void)
{
	oconf = ocfg_create();

	ody_store_reload(oconf, CONFIG_PATH"/ody.conf");

	clear();
	return;
}


static void clean_ody(void)
{
	ody_store_save(oconf);
	ody_store_unload(oconf);
	ocfg_free(oconf);
	oconf = NULL;
	
	if (OSTYPE)
		cmd_restore();
	clear();
	return;
}
