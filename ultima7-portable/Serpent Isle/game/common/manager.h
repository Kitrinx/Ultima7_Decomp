#ifndef MANAGER_H
#define MANAGER_H

#include "cacheent.h"
#include "rescache.h"

/* A table of blocks, each loaded on demand by the derived class. */
class ResourceManager : public CacheManager {
public:
	int16_t count;
	CacheEntry **slots;
	CacheEntry *cur;
	void init(RecordCache *o, int16_t n);
	int32_t checksum(int16_t i);
	void setSlot(int16_t i, CacheEntry *p);
	void releaseSlot(int16_t i, CacheEntry *p, uint8_t keep);
	virtual int32_t load(int16_t i) = 0;
	virtual int32_t locate(int16_t i, int16_t j) = 0;
	/* a number outside the table has no entry */
	CacheEntry *slot(int16_t i) { return i >= 0 && i < count ? slots[i] : 0; }
	uint8_t loaded(int16_t i) { return slot(i) != 0; }
	uint8_t isCurrent() { return cur == own->mru->next; }
	void need(int16_t i) { if (i >= 0 && i < count && !slots[i]) load(i); }
	void use(int16_t i)
	{
		need(i);
		cur = slot(i);
		if (cur == 0)
			return;
		if (!isCurrent())
			Cache_touchEntry(own, cur);
	}
	void fetch(int16_t i)
	{
		if (loaded(i))
			return;
		use(i);
	}
	void find(int16_t i)
	{
		if (loaded(i)) {
			cur = slot(i);
		} else {
			use(i);
			cur = slot(i);
		}
	}
	void select(int16_t i)
	{
		if (loaded(i)) {
			cur = slot(i);
			if (!isCurrent())
				Cache_touchEntry(own, cur);
		} else {
			use(i);
			cur = slot(i);
		}
	}
	CacheEntry *entry(int16_t i)
	{
		use(i);
		return slot(i);
	}
	void evict(int16_t i)
	{
		use(i);
		Cache_releaseEntry(own, slots[i]);
	}
	int32_t get(int16_t i)
	{
		need(i);
		cur = slot(i);
		if (cur == 0)
			return 0;
		if (!isCurrent())
			Cache_touchEntry(own, cur);
		return cur->address;
	}
};

#endif
