#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "dcl.h"
#include "format.h"
#include "sizedef.h"

static int change_data(unsigned int id, const char *title);
static void print_doc(Laparc *doc, void *ctx);

void rename_doc(void)
{
	while (1)
	{
		char new_title[TITLE_MAX_LEN + 1];
		char idstr[ID_LEN + 1];

		clear();
		ody_doc_visit_all(ocfg_headptr(oconf), print_doc, NULL);
		printf("\n[Q]uit\n\n");

		printf("ID: ");
		getstr(idstr, ID_LEN + 1);

		if (!isdigit(*idstr)) {
			if (!strcmp(idstr, "q") || !strcmp(idstr, "Q"))
				return;
			else {
				printf("Input error\n");
				gen_sleep(2);
				continue;
			}
		}
		
		printf("new title:");
		getstr(new_title, TITLE_MAX_LEN);
		if (!strcmp(new_title, "q") || !strcmp(new_title, "Q"))
			break;

		if (change_data(stoi(idstr), new_title)) {
			continue;
		}
		printf("\nFinish\n");
		
		gen_sleep(2);
	}
	return;
}

static int change_data(unsigned int id, const char *title)
{
	if (ody_doc_rename(oconf, id, title)) {
		printerr("don't exist document id:%u\n", id);
		gen_sleep(3);
		clear();
		return 1;
	}

	return 0;
}


static void print_doc(Laparc *doc, void *ctx)
{
	(void)ctx;
	printf("%u.%s\n", lap_get_id(doc), lap_get_title(doc));
	return;
}
