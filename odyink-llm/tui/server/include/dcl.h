#ifndef DCL_H
#define DCL_H

#include <stdio.h>
#include "libody.h"

#define CONFIG_PATH "./"

extern Odyconf *oconf;

void install_ody(void);
void doc_index(void);
void import_doc(void);
void delete_doc(void);
void rename_doc(void);
void open_doc(Laparc *ptr);
void options(void);
void about(void);
void reinstall(void);


//OS Commands
	void clear(void);
	void cmd_init(void);
	void cmd_restore(void);
	void gen_sleep(int seconds);
//

// Input
	char *getstr(char *s, int n);
	char getchr(void);
	char *file_getline(char *s, int n, FILE *stream);
//

#endif
