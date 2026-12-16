#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "dcl.h"
#include "format.h"
#include "sizedef.h"
#include "install_info_type.h"


enum steps{START, SET_DATA_PATH, SET_EDITOR, READY_TO_INSTALL, INSTALL
	, FINISH, END};

static unsigned int step(unsigned int st);
static int start(void);
static int set_data_path(void);
static int set_editor(void);
static int ready_to_install(void);
static int install(void);
static int finish(void);
static int set_info_path(char *s);

struct install_info info;


void install_ody(void)
{
	clear();
	for (unsigned int st = START; (st = step(st)) != END;)
		;
	return;
}


static unsigned int step(unsigned int st)
{
	clear();

	switch (st) {
	case START:
		st += start();
		break;
	case SET_DATA_PATH:
		st += set_data_path();
		break;
	case SET_EDITOR:
		st += set_editor();
		break;
	case READY_TO_INSTALL:
		st += ready_to_install();
		break;
	case INSTALL:
		st += install();
		break;
	case FINISH:
		st += finish();
		break;
	}

	return st;
}


static int start(void)
{
	clear();
	printf("Welcome to Odyink\n");
	printf("Enter to continue OR [Q] to quit\n");

	if (toupper(getchr()) == 'Q') {
		clear();
		exit(0);
	}

	return 1;
}

static int set_data_path(void)
{
	char tmpstr[SIZE_BIG + 1];

	clear();
	printf("./odydata/ AS default data path\n\n");

	printf("Enter to using default\n");
	printf("[Q]uit      [B]ack\n\n");

	printf("Data path: ");

	getstr(tmpstr, SIZE_BIG + 1);
	if (!strcmp(tmpstr, "q") || !strcmp(tmpstr, "Q")) {
		clear();
		exit(0);
	}
	else if (toupper(*tmpstr) == 'B') {
		return -1;
	}
	set_info_path(tmpstr);
	return 1;
}

static int set_editor(void)
{
	char tmpstr[SIZE_BIG + 1];
	const char *default_editor = OSTYPE ? "notepad.exe" : "gedit";

	clear();
	printf("%s AS default editor\n\n", default_editor);

	printf("Enter to use default\n");
	printf("[Q]uit      [B]ack\n\n");

	printf("Editor: ");

	getstr(tmpstr, SIZE_BIG + 1);
	if (!strcmp(tmpstr, "q") || !strcmp(tmpstr, "Q")) {
		clear();
		exit(0);
	}
	else if (!strcmp(tmpstr, "b") || !strcmp(tmpstr, "B")) {
		return -1;
	}
	if (*tmpstr == '\0')
		strcpy(info.editor, default_editor);
	else
		strcpy(info.editor, tmpstr);
	return 1;
}

static int ready_to_install(void)
{
	clear();
	printf("Enter to be start install\n");
	printf("[Q]uit      [B]ack\n");

	switch ( toupper(getchr()) ) {
	case 'Q':
		clear();
		exit(0);
	case 'B':
		return -1;
	default:
		clear();
		return 1;
	}
}

static int install(void)
{
	Odyconf *conf = ocfg_create();

	ocfg_setup(conf, info.path.data_dir, NULL);
	ocfg_set_editor(conf, info.editor);
	if (ocfg_save(conf, CONFIG_PATH"/ody.conf")) {
		ocfg_free(conf);
		return 1;
	}
	ody_store_init(conf);
	ody_store_seed_sample(conf);
	ody_log_event(conf, "Install Odyink");
	ocfg_free(conf);
	return 1;
}

static int finish(void)
{
	clear();
	printf("Odyink has been installed\n");
	printf("Enter to be continue\n");
	getchr();
	clear();
	return 1;
}

static int set_info_path(char *tmpstr)
{
	strcpy(tmpstr, to_unixpath(fmt_path(tmpstr)));
	if (*tmpstr == '\0')
		strcpy(info.path.data_dir, "./odydata/");
	else
		strcpy(info.path.data_dir, tmpstr);
	strcpy(info.path.index, cat("%s/%s", info.path.data_dir, "index.dat"));
	strcpy(info.path.doc, cat("%s/%s", info.path.data_dir, "doc/"));
	strcpy(info.path.log, cat("%s/%s", info.path.data_dir, "odyink.log"));
	return 0;
}
