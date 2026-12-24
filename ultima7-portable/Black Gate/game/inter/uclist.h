#ifndef UCLIST_H
#define UCLIST_H

#include "ucvalue.h"

extern Node ResultNode;
extern Value ScratchValue;
int8_t ParseWholeNumber(int16_t *result, char *s);
Node *GetListNode(Value *value, int16_t index);

/* Element i of the usecode value at v as an int, or element 1 as an item reference. */
#define ARG(v, i)   GetListNode(v, i)->toInt()
#define ITEM_ARG(v) GetItemRef(GetListNode(v, 1))

#endif
