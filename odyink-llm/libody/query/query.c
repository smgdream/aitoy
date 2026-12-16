#include <stdint.h>
#include <string.h>
#include "libody.h"

uint32_t ody_doc_visit_all(void *headptr, OdyDocVisitor visit, void *ctx)
{
	uint32_t cnt = 0;
	Laparc *tmp = NULL;

	lap_arc_for_each(tmp, headptr) {
		if (visit != NULL)
			visit(tmp, ctx);
		++cnt;
	}
	return cnt;
}

uint32_t ody_doc_search(void *headptr, const char *keyword
	, OdyDocVisitor visit, void *ctx)
{
	uint32_t cnt = 0;
	Laparc *tmp = NULL;

	lap_arc_for_each(tmp, headptr) {
		if (strstr(lap_get_title(tmp), keyword)) {
			if (visit != NULL)
				visit(tmp, ctx);
			++cnt;
		}
	}
	return cnt;
}

Laparc *ody_doc_page_next(void *headptr, Laparc *page, int lines)
{
	if (page == NULL)
		return NULL;
	return lap_prev_arc_n(headptr, page, lines);
}

Laparc *ody_doc_page_prev(void *headptr, Laparc *page, int lines)
{
	if (page == NULL)
		return NULL;
	return lap_next_arc_n(headptr, page, lines);
}

uint32_t ody_doc_page_visit(void *headptr, Laparc *page, int lines
	, OdyDocVisitor visit, void *ctx)
{
	uint32_t cnt = 0;

	while (page != NULL && cnt < (uint32_t)lines) {
		if (visit != NULL)
			visit(page, ctx);
		++cnt;
		page = lap_prev_arc(headptr, page);
	}
	return cnt;
}
