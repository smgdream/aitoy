#include <stdio.h>
#include <ctype.h>
#include "dcl.h"

void options(void)
{
	while (1)
	{
		clear();
		printf("\n[H]elp\n");
		printf("\n[A]bout\n");
		printf("\n[C]hange website\n");
		printf("\n[U]ninstall\n");
		printf("\n[B]ack\n");
		printf("\n\ninput: ");
		
		switch (toupper(getchr())) {
		case 'H':
			help();
			break;
		case 'A':
			about();
			break;
		case 'C':
			change_website();
			break;
		case 'U':
			uninstall();
			break;
		case 'B':
			return;
			break;
		default:
			printerr("input error\n");
			gen_sleep(2);
			break;
		}
		continue;
	}
	return;
}
