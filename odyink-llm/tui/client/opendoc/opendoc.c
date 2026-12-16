#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "dcl.h"
#include "lap.h"
#include "opendoc.h"

static int open_text(const char *path, const char *type);
static int open_exec(const char *path, const char *type);
static int doc_act(void);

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
			op = open_text(path, type);
		}
		else {
			op = open_exec(path, type);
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


static int open_text(const char *path, const char *type)
{
	if (!strcmp(type, "txt")) {
		view_text(path);
	}
	else if (!strcmp(type, "md")) {
		md_reader(path);
	}
	return doc_act();
}


static int open_exec(const char *path, const char *type)
{
	view_text(path);
	printf("Do you want to run this execable document? [Y/n]");
	if (toupper(getchr()) == 'Y') {
		clear();
		ody_doc_exec(path, type);
	}
	clear();
	return doc_act();
}


static int doc_act(void)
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
