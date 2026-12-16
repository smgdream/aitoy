#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "dcl.h"
#include "lap.h"
#include "opendoc.h"

static int openText(const char *path, const char *type);
static int openExec(const char *path, const char *type);
static int docAct(void);

enum OP_TAB{QUIT, PREV, THIS, NEXT};

void open_doc(Laparc *ptr)
{
	while (1) {
		const char *type = lap_get_type(ptr);
		const char *path;
		OdyDocKind kind;
		int op = 0;

		kind = ody_doc_kind(type);

		clear();
		if (kind == ODY_DOC_UNKNOWN) {
			printerr("error: undefine type [%s]\n", type);
			gen_sleep(2);
			clear();
			return;
		}
		if (ody_fetch_document(oconf, ocfg_website(oconf)
			, lap_get_id(ptr), type)) {
			printerr("Network error!\n");
			gen_sleep(2);
			clear();
			return;
		}
		path = ody_doc_path(oconf, lap_get_id(ptr), type);
		if (kind == ODY_DOC_TEXT) {
			op = openText(path, type);
		}
		else {
			op = openExec(path, type);
		}
		ody_cache_remove_document(oconf, lap_get_id(ptr), type);

		switch (op) {
		case NEXT:
			ptr = ody_doc_next(ocfg_headptr(oconf), ptr);
			break;
		case PREV:
			ptr = ody_doc_prev(ocfg_headptr(oconf), ptr);
			break;
		case THIS:
			break;
		case QUIT:
			return;
			break;
		}
	}
	return;
}


static int openText(const char *path, const char *type)
{
	if (!strcmp(type, "txt")) {
		viewText(path);
	}
	else if (!strcmp(type, "md")) {
		mdReader(path);
	}
	return docAct();
}


static int openExec(const char *path, const char *type)
{
	viewText(path);
	printf("Do you want to run this execable document? [Y/n]");
	if (toupper(getchr()) == 'Y') {
		clear();
		ody_doc_exec(path, type);
	}
	clear();
	return docAct();
}


static int docAct(void)
{
	while (1) {
		printf("\n\n");
		printf("[P]rev   [Q]uit    [N]ext\n");
		printf("\n");
		printf("input: ");

		switch (toupper(getchr())) {
		case 'N':
			return NEXT;
			break;
		case 'P':
			return PREV;
			break;
		case 'Q':
			return QUIT;
			break;
		default:
			printerr("input error\n");
			gen_sleep(1);
			break;
		}
		continue;
	}
	return QUIT;
}
