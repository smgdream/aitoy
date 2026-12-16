#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "libody.h"

void runSh(const char *fpath);
void runBat(const char *fpath);
void runC(const char *fpath);
void runCpp(const char *fpath);
void runPy(const char *fpath);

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
		runSh(fpath);
	}
	else if (!strcmp(type, "bat")) {
		runBat(to_winpath(fpath));
	}
	else if (!strcmp(type, "c")) {
		runC(fpath);
	}
	else if (!strcmp(type, "cpp")) {
		runCpp(fpath);
	}
	else if (!strcmp(type, "py")) {
		runPy(fpath);
	}
	else {
		return 1;
	}
	return 0;
}

int ody_doc_edit(const char *fpath)
{
	if (fpath == NULL)
		return 1;
	if (OSTYPE)
		return system(cat("notepad.exe %s", fpath));
	else
		return system(cat("gedit %s", fpath));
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
