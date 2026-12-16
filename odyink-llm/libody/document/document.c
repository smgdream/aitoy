#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "libody.h"

void run_sh(const char *fpath);
void run_bat(const char *fpath);
void run_c(const char *fpath);
void run_cpp(const char *fpath);
void run_py(const char *fpath);

OdyDocKind ody_doc_kind(const char *type)
{
	if (type == NULL)
		return ODY_DOC_UNKNOWN;
	if (!strcmp(type, "txt")
	 || !strcmp(type, "md"))
		return ODY_DOC_TEXT;
	if (!strcmp(type, "sh")
	 || !strcmp(type, "bat")
	 || !strcmp(type, "c")
	 || !strcmp(type, "cpp")
	 || !strcmp(type, "py"))
		return ODY_DOC_EXEC;
	return ODY_DOC_UNKNOWN;
}

const char *ody_doc_path(Odyconf *conf, uint32_t id, const char *type)
{
	static char path[SIZE_BIG + 1];

	sprintf(path, "%s/%u.%s", ocfg_doc(conf), id, type);
	return path;
}

int ody_doc_exec(const char *fpath, const char *type)
{
	if (fpath == NULL || type == NULL)
		return 1;
	if (!strcmp(type, "sh")) {
		run_sh(fpath);
	}
	else if (!strcmp(type, "bat")) {
		run_bat(to_winpath(fpath));
	}
	else if (!strcmp(type, "c")) {
		run_c(fpath);
	}
	else if (!strcmp(type, "cpp")) {
		run_cpp(fpath);
	}
	else if (!strcmp(type, "py")) {
		run_py(fpath);
	}
	else {
		return 1;
	}
	return 0;
}

int ody_doc_edit(Odyconf *conf, const char *fpath)
{
	const char *doc_editor;

	if (conf == NULL || fpath == NULL)
		return 1;
	doc_editor = ocfg_editor(conf);
	return system(cat("%s %s", doc_editor, fpath));
}

Laparc *ody_doc_next(void *headptr, Laparc *ptr)
{
	return (lap_next_arc(headptr, ptr) != NULL) ?
		lap_next_arc(headptr, ptr) : ptr;
}

Laparc *ody_doc_prev(void *headptr, Laparc *ptr)
{
	return (lap_prev_arc(headptr, ptr) != NULL) ?
		lap_prev_arc(headptr, ptr) : ptr;
}
