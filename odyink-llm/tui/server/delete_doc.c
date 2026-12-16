#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "dcl.h"
#include "sizedef.h"


static int del_data(unsigned int id);
static void print_doc(Laparc *doc, void *ctx);


void delete_doc(void)
{
	while (1)
	{
		char idstr[ID_LEN + 1];
		
		clear();
		ody_doc_visit_all(ocfg_headptr(oconf), print_doc, NULL);

		printf("\n[Q] return to the index\n\n");

		printf("DocID:");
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

		printf("Sure to delete [Y/n]:");
		if (toupper(getchr()) != 'Y')
			continue;
		
		if (del_data(stoi(idstr))) {
			continue;
		}
		printf("\nFinish\n");

		gen_sleep(2);
	}
	return;
}

static int del_data(unsigned int id)
{
	if (ody_doc_remove(oconf, id)) {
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
