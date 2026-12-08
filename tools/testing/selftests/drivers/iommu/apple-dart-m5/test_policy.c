/* SPDX-License-Identifier: GPL-2.0-only */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "policy.h"
static od_u64 slot,descriptor;
static unsigned cas_calls,pins,reads,flushes;
static int cas_error,read_error,flush_error;
static int cas(void *ctx)
{
	assert(ctx==&slot);cas_calls++;
	if(cas_error) return cas_error;
	if(slot) return 0;
	slot=descriptor;return 1;
}
static void pin(void *ctx){assert(ctx==&slot && slot==descriptor);pins++;}
static int readback(void *ctx){assert(ctx==&slot && pins==1);reads++;return read_error;}
static int flush(void *ctx){assert(ctx==&slot && pins==1 && reads==1);flushes++;return flush_error;}
static void reset(void){slot=cas_calls=pins=reads=flushes=0;cas_error=read_error=flush_error=0;}
int main(void)
{
	od_u64 base=0x103ffeac000ULL,end=base+0x30000;
	assert(od_declarations(base,end,base,2,1ULL<<40,1ULL<<36));
	assert(!od_declarations(base,end,base+OD_PAGE,2,1ULL<<40,1ULL<<36));
	assert(!od_declarations(base+1,end,base+1,2,1ULL<<40,1ULL<<36));
	assert(!od_declarations(base,end+1,base,2,1ULL<<40,1ULL<<36));
	assert(!od_declarations(base,end,base,12,1ULL<<40,1ULL<<36));
	assert(!od_declarations(base,end,base,0,1ULL<<40,1ULL<<36));
	assert(!od_declarations(base,end,base,2,0,1ULL<<36));
	assert(!od_declarations(base,end,base,2,1ULL<<40,1ULL<<42));
	assert(!od_disjoint(UINT64_MAX-10,20,0,1));
	assert(!od_disjoint(OD_IOVA,OD_SLOT_BYTES,OD_IOVA+OD_SLOT_BYTES-1,2));
	assert(od_disjoint(OD_IOVA,OD_SLOT_BYTES,OD_IOVA+OD_SLOT_BYTES,OD_PAGE));
	descriptor=od_descriptor(0x10010000000ULL,0);
	assert(descriptor && ((descriptor&~1ULL)<<4)==0x10010000000ULL);
	assert(od_descriptor(0x10010000000ULL,1)==(descriptor|(0xfffULL<<40)));
	assert(!od_descriptor(1ULL<<42,0) && !od_descriptor(0x10010000001ULL,1));
	const struct od_publish_ops ops={cas,pin,readback,flush};
	for(unsigned mode=0;mode<5;mode++) {
		int published=0,read=0,flushed=0;reset();
		if(mode==0) slot=0xfedcba9876543210ULL;
		if(mode==1) cas_error=-14;
		if(mode==2) read_error=-5;
		if(mode==3) flush_error=-110;
		int result=od_publish(&slot,&ops,&published,&read,&flushed);
		assert(cas_calls==1);
		if(mode<2) {assert(result<0 && !published && !pins && !reads && !flushes);}
		else {
			assert(published && pins==1 && reads==1 && slot==descriptor);
			assert(mode==2 ? (!read && !flushes) : (read && flushes==1));
			assert(mode==4 ? (!result && flushed) : (result<0 && !flushed));
			assert(od_publish(&slot,&ops,&published,&read,&flushed)==-16 && cas_calls==1 && pins==1);
		}
		if(mode==0) assert(slot==0xfedcba9876543210ULL);
	}
	puts("Actual publication policy: occupied/access-error no publication; readback/flush failure retains pin; repeat refused; geometry and exclusions PASS");
}
