#include <string.h>
#include "libody.h"

#ifndef SIZEDEF_H
#define SIZEDEF_H 

#define SIZE_4K 4096
#define SIZE_BIG 1024
#define SIZE_MED 256
#define SIZE_SML 32

#endif


char *to_winpath(const char *fpath)
{
	static char tmpe_path[SIZE_BIG];
	strcpy(tmpe_path, fpath);

	for (int i = 0; tmpe_path[i] != '\0'; ++i) {
		if (tmpe_path[i] == '/')
			tmpe_path[i] = '\\';
	}
	return tmpe_path;
}


char *to_unixpath(const char *fpath)
{
	static char tmpe_path[SIZE_BIG];
	strcpy(tmpe_path,fpath);

	for (int i = 0; tmpe_path[i] != '\0'; ++i) {
		if (tmpe_path[i] == '\\')
			tmpe_path[i] = '/';
	}
	return tmpe_path;
}
