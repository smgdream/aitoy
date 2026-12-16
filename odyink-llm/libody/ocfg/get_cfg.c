#include "ocfg_type.h"
#include "ostype.h"

/* 
 * 
 */
void *ocfg_headptr(Odyconf *ptr)
{
	return ptr->headptr;
}

/* 
 * 
 */
const char *ocfg_data_dir(Odyconf *ptr)
{
	return ptr->path.data_dir;
}

/* 
 * 
 */
const char *ocfg_website(Odyconf *ptr)
{
	return ptr->path.website;
}

const char *ocfg_editor(const Odyconf *ptr)
{
	if (ptr->path.editor[0] == '\0')
		return OSTYPE ? "notepad.exe" : "gedit";
	return ptr->path.editor;
}

/* 
 * 
 */
const char *ocfg_data_file(Odyconf *ptr)
{
	return ptr->path.data_file;
}

/* 
 * 
 */
const char *ocfg_doc(Odyconf *ptr)
{
	return ptr->path.doc;
}

/* 
 * 
 */
const char *ocfg_log(Odyconf *ptr)
{
	return ptr->path.log;
}
