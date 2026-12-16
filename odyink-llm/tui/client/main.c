/*
 * odyink client: A Document reader
 * Author: smgdream
 * Version: 0.6.1b
 * Modify date: 2022-07-15 (UTC+8)
 */

#include <stdio.h>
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

	clear();
	printf("Getting data...\n");
	if (!ody_fetch_index(oconf, ocfg_website(oconf))) {
		ody_store_load(oconf);
		doc_index();
	}
	else {
		clear();
		printf("Network error!\n");
		gen_sleep(2);
	}

	clean_ody();
	return 0;
}


static void init_ody(void)
{
	oconf = ocfg_create();

	ocfg_set_path(oconf, CONFIG_PATH"/ody.conf");
	ocfg_set_headptr(oconf, NULL);

	clear();
	return;
}


static void clean_ody(void)
{
	ody_store_unload(oconf);
	ody_cache_clean(oconf);
	ocfg_free(oconf);
	oconf = NULL;

	if (OSTYPE)
		cmd_restore();
	clear();
	return;
}
