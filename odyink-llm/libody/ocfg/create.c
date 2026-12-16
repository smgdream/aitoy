#include <stdlib.h>
#include "ocfg_type.h"

/* 
 * 
 */
Odyconf *ocfg_create(void)
{
	return (Odyconf *)calloc(1, sizeof(Odyconf));
}
