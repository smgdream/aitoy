#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "libody.h"

static int make_dir(const char *dir);

int ody_store_init(Odyconf *conf)
{
	if (conf == NULL)
		return 1;
	if (make_dir(ocfg_data_dir(conf)))
		return 1;
	if (make_dir(ocfg_doc(conf)))
		return 1;
	return filecreate(ocfg_data_file(conf), 'b');
}

int ody_store_seed_sample(Odyconf *conf)
{
	void *headptr;

	if (conf == NULL)
		return 1;
	headptr = lap_load_data(ocfg_data_file(conf));
	lap_arc_add(headptr, "nofile", "Hello odyink", NULL, NULL);
	lap_arc_set(lap_first_arc(headptr), LAP_NOID, "txt", NULL);
	lap_save_data(headptr, ocfg_data_file(conf));
	lap_close_data(headptr);

	fnewout(cat("%s/%s", ocfg_doc(conf), "0.txt"),
			"Hello this is Odyink\n"
			"\n"
			"Odyink is make by smgdream\n");
	return 0;
}

int ody_store_load(Odyconf *conf)
{
	if (conf == NULL || !fexist(ocfg_data_file(conf)))
		return 1;
	if (ocfg_headptr(conf) != NULL)
		lap_close_data(ocfg_headptr(conf));
	ocfg_set_headptr(conf, lap_load_data(ocfg_data_file(conf)));
	return 0;
}

int ody_store_save(Odyconf *conf)
{
	if (conf == NULL || ocfg_headptr(conf) == NULL)
		return 1;
	return lap_save_data(ocfg_headptr(conf), ocfg_data_file(conf));
}

int ody_store_unload(Odyconf *conf)
{
	if (conf == NULL)
		return 1;
	if (ocfg_headptr(conf) != NULL)
		lap_close_data(ocfg_headptr(conf));
	ocfg_set_headptr(conf, NULL);
	return 0;
}

int ody_store_reload(Odyconf *conf, const char *cfg_file)
{
	if (conf == NULL || cfg_file == NULL)
		return 1;
	ocfg_set_path(conf, cfg_file);
	return ody_store_load(conf);
}

int ody_doc_import(Odyconf *conf, const char *src, const char *title)
{
	Laparc *last;

	if (conf == NULL || src == NULL || title == NULL)
		return 1;
	if (lap_arc_add(ocfg_headptr(conf), get_filetype(src), title
		, src, ocfg_doc(conf)))
		return 1;

	last = lap_last_arc(ocfg_headptr(conf));
	if (last != NULL)
		ody_log_event(conf, cat("Import: %u %s"
			, lap_get_id(last), lap_get_type(last)));
	return 0;
}

int ody_doc_remove(Odyconf *conf, uint32_t id)
{
	Laparc *ptr;

	if (conf == NULL)
		return 1;
	ptr = lap_arc_get(ocfg_headptr(conf), id);
	if (ptr == NULL)
		return 1;
	lap_arc_remove(ptr, ocfg_doc(conf));
	ody_log_event(conf, cat("Delete: %u", id));
	return 0;
}

int ody_doc_rename(Odyconf *conf, uint32_t id, const char *title)
{
	Laparc *ptr;

	if (conf == NULL || title == NULL)
		return 1;
	ptr = lap_arc_get(ocfg_headptr(conf), id);
	if (ptr == NULL)
		return 1;
	lap_arc_change(ptr, NULL, title, NULL, NULL);
	ody_log_event(conf, cat("Rename: %u", id));
	return 0;
}

void ody_store_delete_all(Odyconf *conf)
{
	const char *data_dir;

	if (conf == NULL)
		return;
	data_dir = ocfg_data_dir(conf);
	if (data_dir == NULL || *data_dir == '\0'
	 || !strcmp(data_dir, "/") || !strcmp(data_dir, "\\")
	 || !strcmp(data_dir, ".") || !strcmp(data_dir, "./")
	 || !strcmp(data_dir, "..") || !strcmp(data_dir, "../"))
		return;

	if (OSTYPE)
		system(cat("rmdir /s /q \"%s\"", to_winpath(data_dir)));
	else
		system(cat("rm -rf -- \"%s\"", to_unixpath(data_dir)));
	return;
}

void ody_uninstall(Odyconf *conf, const char *cfg_file)
{
	ody_store_delete_all(conf);
	if (cfg_file != NULL)
		remove(cfg_file);
	return;
}

static int make_dir(const char *dir)
{
	if (OSTYPE)
		return system(cat("mkdir \"%s\" 2> nul", to_winpath(dir)));
	else
		return system(cat("mkdir -p \"%s\"", to_unixpath(dir)));
}
