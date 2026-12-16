#include <stdlib.h>
#include "lap_types.h"
#include "list.h"

/* 
 * 
 */
struct list_head *list_head_create()
{
	struct list_head *head_node = malloc(sizeof(struct list_head));
	if (head_node == NULL)
		return NULL;
	head_node->nextp = head_node;
	head_node->prevp = head_node;
	return head_node;
}
