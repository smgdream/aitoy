#include <stdio.h>
#include <string.h>
#include "ocfg_type.h"
#include "libody.h"

static void set_paths(Odyconf *ptr);
static void trim_slash(char *s);


Odyconf *ocfg_set_path(Odyconf *ptr, const char *cfg_file)
{
	char tmpstr[SIZE_BIG + 1];
	FILE *fp = fopen(cfg_file, "r");

	ptr->path.data_dir[0] = '\0';
	ptr->path.website[0] = '\0';
	ptr->path.editor[0] = '\0';
	if (fp != NULL) {
		while (fgets(tmpstr, sizeof tmpstr, fp) != NULL) {
			sscanf(tmpstr, "datapath=%s", ptr->path.data_dir);
			sscanf(tmpstr, "website=%s", ptr->path.website);
			sscanf(tmpstr, "editor=%[^\r\n]", ptr->path.editor);
		}
		fclose(fp);
	}
	trim_slash(ptr->path.website);
	set_paths(ptr);

	return ptr;
}


Odyconf *ocfg_setup(Odyconf *ptr, const char *data_dir, const char *website)
{
	if (data_dir == NULL)
		ptr->path.data_dir[0] = '\0';
	else
		strcpy(ptr->path.data_dir, data_dir);
	if (website == NULL)
		ptr->path.website[0] = '\0';
	else
		strcpy(ptr->path.website, website);
	trim_slash(ptr->path.website);
	set_paths(ptr);
	return ptr;
}


Odyconf *ocfg_set_website(Odyconf *ptr, const char *website)
{
	if (website == NULL)
		ptr->path.website[0] = '\0';
	else
		strcpy(ptr->path.website, website);
	trim_slash(ptr->path.website);
	return ptr;
}

Odyconf *ocfg_set_editor(Odyconf *ptr, const char *editor)
{
	if (editor == NULL || editor[0] == '\0')
		strcpy(ptr->path.editor, OSTYPE ? "notepad.exe" : "gedit");
	else
		strcpy(ptr->path.editor, editor);
	return ptr;
}


int ocfg_save(const Odyconf *ptr, const char *cfg_file)
{
	const char *editor = ptr->path.editor;

	if (ptr->path.website[0] != '\0') {
		if (editor[0] != '\0')
			return fnewout(cfg_file, cat("datapath=%s\nwebsite=%s\neditor=%s\n"
				, ptr->path.data_dir, ptr->path.website, editor));
		return fnewout(cfg_file, cat("datapath=%s\nwebsite=%s\n"
			, ptr->path.data_dir, ptr->path.website));
	}
	if (editor[0] != '\0')
		return fnewout(cfg_file, cat("datapath=%s\neditor=%s\n"
			, ptr->path.data_dir, editor));
	return fnewout(cfg_file, cat("datapath=%s\n", ptr->path.data_dir));
}


Odyconf *ocfg_set_headptr(Odyconf *ptr, void *headptr)
{
	ptr->headptr = headptr;
	return ptr;
}


static void set_paths(Odyconf *ptr)
{
	strcpy(ptr->path.data_file, cat("%s/%s", ptr->path.data_dir,"index.dat"));
	strcpy(ptr->path.doc, cat("%s/%s", ptr->path.data_dir,"doc/"));
	strcpy(ptr->path.log, cat("%s/%s", ptr->path.data_dir,"odyink.log"));
	return;
}


static void trim_slash(char *s)
{
	char *end = s + strlen(s);

	while (end > s && end[-1] == '/')
		*--end = '\0';
	return;
}
