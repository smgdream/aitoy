#ifndef LIBODY_H
#define LIBODY_H

#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#include "sizedef.h"
#include "ostype.h"
#include "format.h"
#include "lap.h"
#include "ocfg.h"

#define UTC 0
#define printerr(...) fprintf(stderr, __VA_ARGS__)

#ifndef ODYINK_VERSION
#define ODYINK_VERSION "unknown"
#endif

// Document store
int ody_store_init(Odyconf *conf);
int ody_store_seed_sample(Odyconf *conf);
int ody_store_load(Odyconf *conf);
int ody_store_save(Odyconf *conf);
int ody_store_unload(Odyconf *conf);
int ody_store_reload(Odyconf *conf, const char *cfg_file);
int ody_doc_import(Odyconf *conf, const char *src, const char *title);
int ody_doc_remove(Odyconf *conf, uint32_t id);
int ody_doc_rename(Odyconf *conf, uint32_t id, const char *title);
void ody_store_delete_all(Odyconf *conf);
void ody_uninstall(Odyconf *conf, const char *cfg_file);

// Query
typedef void (*OdyDocVisitor)(Laparc *doc, void *ctx);
uint32_t ody_doc_visit_all(void *headptr, OdyDocVisitor visit, void *ctx);
uint32_t ody_doc_search(void *headptr, const char *keyword
	, OdyDocVisitor visit, void *ctx);
Laparc *ody_doc_page_next(void *headptr, Laparc *page, int lines);
Laparc *ody_doc_page_prev(void *headptr, Laparc *page, int lines);
uint32_t ody_doc_page_visit(void *headptr, Laparc *page, int lines
	, OdyDocVisitor visit, void *ctx);

// Document
typedef enum {
	ODY_DOC_UNKNOWN = 0,
	ODY_DOC_TEXT,
	ODY_DOC_EXEC
} OdyDocKind;

OdyDocKind ody_doc_kind(const char *type);
const char *ody_doc_path(Odyconf *conf, uint32_t id, const char *type);
int ody_doc_exec(const char *fpath, const char *type);
int ody_doc_edit(Odyconf *conf, const char *fpath);
Laparc *ody_doc_next(void *headptr, Laparc *ptr);
Laparc *ody_doc_prev(void *headptr, Laparc *ptr);

// Network
int ody_fetch_index(Odyconf *conf, const char *website);
int ody_fetch_document(Odyconf *conf, const char *website, uint32_t id
	, const char *type);
int ody_change_website(Odyconf *conf, const char *website
	, const char *cfg_file);
void ody_cache_clean(Odyconf *conf);
void ody_cache_remove_document(Odyconf *conf, uint32_t id, const char *type);

// Log
void ody_log_event(Odyconf *conf, const char *event);

// Files
int fexist(const char *fpath);
int filecreate(const char *fpath, char flag);
int fnewout(const char *fpath, const char *text);
int faddout(const char *fpath, const char *text);
int fcopy(const char *source, const char *target);
int fgeti(const char *fpath);

// Process
int stoi(const char *numstr);
char *itos(int number);
const char *timestr(int zone);
void arrclean(char *s, int size);
const char *get_filetype(const char *fpath);
char *to_unixpath(const char *fpath);
char *to_winpath(const char *fpath);
char *fmt_path(char *path);
char *cat(const char *fmt, ...);

// Other
const char *str2ptr(const char *s);

#ifdef __cplusplus
}
#endif
#endif
