#ifndef UCLIST_H
#define UCLIST_H

#include "ucvalue.h"
#include "typefram.h"
#include "gametype.h"

extern Node ResultNode;
extern Value ScratchValue;
int8_t ParseWholeNumber(int16_t *result, char *s);
Node *GetListNode(Value *value, int16_t index);

/* Element i of the usecode value at v as an int, or element 1 as an item reference. */
#define ARG(v, i)   GetListNode(v, i)->toInt()
#define ITEM_ARG(v) GetItemRef(GetListNode(v, 1))

/* A shape from usecode: another game's is a plain number, too large for the packed word. */
inline TypeFrame ShapeArg(int16_t shape)
{
	if (shape >= FIRST_FOREIGN_SHAPE && shape < SHAPE_NUMBERS)
		return TypeFrame(shape, 0);
	return TypeFrame(shape);
}

#endif
