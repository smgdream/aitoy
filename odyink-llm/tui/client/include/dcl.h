#ifndef DCL_H
#define DCL_H

#include <stdio.h>
#include "libody.h"

#define CONFIG_PATH "./"

extern Odyconf *oconf;

void install_ody(void);
void doc_index(void);



// Open Document
	void open_doc(Laparc *ptr);
//

// User options
	void options(void);
	void help(void);
	void about(void);
	void change_website(void);
	void uninstall(void);
//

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
