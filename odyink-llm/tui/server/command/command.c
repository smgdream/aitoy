#include <stdio.h>
#include <stdlib.h>
#include "dcl.h"

#if OSTYPE
	#include <windows.h>
#else 
	#include <unistd.h>
#endif

#ifndef SIZEDEF_H
#define SIZEDEF_H 
#define SIZE_4K 4096
#define SIZE_BIG 1024
#define SIZE_MED 256
#define SIZE_SML 32

#endif


void clear(void)
{
	if (OSTYPE)
		system("cls");
	else
		printf("\033c");
	return;
}

#if OSTYPE
	void gen_sleep(int seconds)
	{
		Sleep(seconds * 1000);
		return;
	}
#else
	void gen_sleep(int seconds)
	{
		sleep(seconds);
		return;
	}
#endif
