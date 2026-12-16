#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "libody.h"

static void normalize_url(char *s);

int ody_change_website(Odyconf *conf, const char *website
	, const char *cfg_file)
{
	char tmpstr[SIZE_BIG + 1];
	char oldwebsite[SIZE_BIG + 1];

	if (conf == NULL || website == NULL || cfg_file == NULL)
		return 1;
	if (strlen(website) > SIZE_BIG)
		return 1;
	strcpy(tmpstr, website);
	normalize_url(tmpstr);
	if (*tmpstr == '\0')
		return 1;
	if (ody_fetch_index(conf, tmpstr))
		return 1;

	strcpy(oldwebsite, ocfg_website(conf));
	ocfg_set_website(conf, tmpstr);
	if (ocfg_save(conf, cfg_file)) {
		ocfg_set_website(conf, oldwebsite);
		return 2;
	}
	if (ody_store_load(conf))
		return 3;
	return 0;
}

static void normalize_url(char *s)
{
	char *beg = s;
	char *end;

	while (*beg != '\0'
	 && (isspace((unsigned char)*beg) || *beg == '\'' || *beg == '"'))
		++beg;
	end = beg + strlen(beg);
	while (end > beg
	 && (isspace((unsigned char)end[-1]) || end[-1] == '\''
	  || end[-1] == '"'))
		--end;
	while (end > beg && end[-1] == '/')
		--end;
	*end = '\0';
	for (char *p = beg; *p != '\0'; ++p) {
		if (*p == '\\')
			*p = '/';
	}
	if (beg != s)
		memmove(s, beg, (size_t)(end - beg) + 1);
	return;
}
