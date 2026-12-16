#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "dcl.h"
#include "format.h"

static void print_doc(Laparc *doc, void *ctx);

enum PT{NEXT, THIS, PREV};

void doc_index(void)
{
	int find_flag = 0;
	int pageturn_flag = THIS;
	Laparc *page = lap_last_arc(ocfg_headptr(oconf));
	char keyword[TITLE_MAX_LEN + 1];
	char ip_str[ID_LEN + 1];

	while (1) {
		clear();

		if (find_flag) {
			uint32_t found;

			found = ody_doc_search(ocfg_headptr(oconf), keyword
				, print_doc, NULL);
			printf("\nfound %u item\n\n\n", found);
			printf("[B]ack to index\n");
			
			find_flag = 0;
		}
		else {
			if (pageturn_flag == NEXT) {
				Laparc *next = ody_doc_page_next(ocfg_headptr(oconf)
					, page, ROW_PER_PAGE);
				if (next != NULL)
					page = next;
			}
			if (pageturn_flag == PREV) {
				Laparc *prev = ody_doc_page_prev(ocfg_headptr(oconf)
					, page, ROW_PER_PAGE);
				if (prev != NULL)
					page = prev;
			}
				
			pageturn_flag = THIS;
			ody_doc_page_visit(ocfg_headptr(oconf), page
				, ROW_PER_PAGE, print_doc, NULL);
			printf("\n\n");
		}
		
		
		printf("[N]ext     [R]efresh [P]rev\n");
		printf("[O]ptions  [S]earch  [E]xit\n");
		printf("\n");
		printf("ID:");

		getstr(ip_str, ID_LEN);

		if (isdigit(*ip_str)) {
			Laparc *ptr = lap_arc_get( ocfg_headptr(oconf), stoi(ip_str) );
			if (ptr == NULL) {
				printerr("don't exist document id:%u\n", stoi(ip_str));
				gen_sleep(3);
				clear();
				continue;
			}

			open_doc(ptr);
			continue;
		}

		switch (toupper(*ip_str)) {
		case 'N':
			pageturn_flag = NEXT;
			break;
		case 'P':
			pageturn_flag = PREV;
			break;
		case 'O':
			options();
			page = lap_last_arc(ocfg_headptr(oconf));
			break;
		case 'S':
			printf("\nKeyword: ");
			getstr(keyword, TITLE_MAX_LEN);
			find_flag = 1;
			break;
		case 'R':
			clear();
			printf("Getting data...\n");
			if (!ody_fetch_index(oconf, ocfg_website(oconf))) {
				ody_store_load(oconf);
				page = lap_last_arc(ocfg_headptr(oconf));
			}
			else {
				clear();
				printf("Network error!\n");
				gen_sleep(2);
			}
			break;
		case 'E':
			return;
			break;
		case 'B':
			find_flag = 0;
			break;
		default:
			printerr("input error\n");
			gen_sleep(2);
			break;
		}
		continue;
	}
	return;
}


static void print_doc(Laparc *doc, void *ctx)
{
	(void)ctx;
	printf("%u.%s\n", lap_get_id(doc), lap_get_title(doc));
	return;
}
