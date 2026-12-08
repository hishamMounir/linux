/* SPDX-License-Identifier: GPL-2.0-only
 * Actual provider helper against inert owned RAM/register/API stubs.
 * No target, sockets, Apple payloads or binary inputs.
 */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stdio.h>
typedef uint64_t u64;typedef uint32_t u32;typedef uint8_t u8;typedef u64 dma_addr_t;
#define PAGE_SIZE 16384
#define GFP_KERNEL 0
#define __GFP_ZERO 0
#define MEMREMAP_WB 1
#define DART_T8110 3
#define APPLE_DART2 2
#define DART_T8110_PARAMS3 8
#define DART_T8110_TCR_TRANSLATE_ENABLE 1
#define DART_T8110_PROTECT 0x200
#define DART_T8110_PROTECT_TTBR_TCR 1
#define DART_T8110_TLB_CMD_OP_FLUSH_SID 1
#define DART_TCR(d,s) (0x1000+4*(s))
#define DART_TTBR(d,s,i) (0x1400+4*(s))
#define IORESOURCE_SYSTEM_RAM 1
#define IORES_DESC_NONE 0
#define REGION_DISJOINT 0
#define DMA_TO_DEVICE 1
#define DMA_BIDIRECTIONAL 2
#define EXPORT_SYMBOL_GPL(x)
#define READ_ONCE(x) (x)
#define ALIGN(v,a) (((v)+(a)-1)&~((a)-1))
#include "policy.h"
struct device_node {int id;};
struct driver {const char *name;};
struct device {struct device_node *of_node;void *bus,*iommu_group,*data;struct driver *driver;int refs;};
struct module {unsigned refs;};
struct page {void *bytes;};
struct of_phandle_args {struct device_node *np;unsigned args_count,args[1];};
struct resource {u64 start,size;};
struct hw {int type,fmt;};
struct apple_dart {struct device *dev;struct hw *hw;void *regs;bool locked;unsigned pgsize,num_streams,oas;u8 *sid_remap;void *sid2group[32];u64 sid_faults[32];struct apple_dart_m5_test *m5_test;};
struct apple_dart_stream_map {struct apple_dart *dart;unsigned long sidmap[1];};
#include "dart-test-api.h"
static struct device_node provider_np={1},dcp_np={2};
static struct driver driver={"apple-dart"};
static struct device provider={.of_node=&provider_np,.driver=&driver},client={.of_node=&dcp_np};
static struct module owner;
static struct hw hw={DART_T8110,APPLE_DART2};
static unsigned char regs[0x2000],segments[32];
static u64 root_page[2048];
static int apple_dart_groups_lock,groups,locks,pm_refs,allocated,mapped;
static unsigned root_maps,cas_calls,read_calls,flush_calls,leaf_cas_calls;
static u64 *owned_l2;
static int fail_pm,fail_alloc,fail_map,fail_flush,ram_busy,cpu;
static bool coherent=true, provider_coherent=true;
static u32 admission_stage;
static struct apple_dart dart;
static struct apple_dart_m5_declaration declaration={0x103ffeac000ULL,0x103ffedc000ULL,0x103ffeac000ULL,2,1ULL<<40,1ULL<<36};
static u64 get_unaligned_le64(const void *p){u64 n;memcpy(&n,p,8);return n;}
static u32 get_unaligned_le32(const void *p){u32 n;memcpy(&n,p,4);return n;}
static u32 readl(const void *p){u32 n;assert(pm_refs==1);read_calls++;memcpy(&n,p,4);return n;}
static void device_lock(struct device *d){assert(d==&provider && !locks);locks++;}
static void device_unlock(struct device *d){assert(d==&provider && locks==1);locks--;}
static void mutex_lock(int *m){assert(m==&apple_dart_groups_lock && !groups);groups++;}
static void mutex_unlock(int *m){assert(m==&apple_dart_groups_lock && groups==1);groups--;}
static int region_intersects(u64 a,u64 n,int f,int desc){assert(a==declaration.root && n==0x30000 && f==1 && desc==0);return ram_busy;}
static struct device_node *of_find_node_by_path(const char *p){return strstr(p,"iommu")?&provider_np:&dcp_np;}
static bool of_machine_is_compatible(const char *p){return !strcmp(p,"apple,j704") || !strcmp(p,"apple,t8142");}
static bool of_device_is_compatible(struct device_node *n,const char *p){return n==&provider_np && !strcmp(p,"apple,t8142-dart");}
static int of_address_to_resource(struct device_node *n,int i,struct resource *r){assert(n==&provider_np && !i);*r=(struct resource){0x286340000ULL,0x20000};return 0;}
static u64 resource_size(struct resource *r){return r->size;}
static bool of_device_is_available(struct device_node *n){assert(n==&dcp_np);return false;}
static bool device_iommu_mapped(struct device *d){assert(d==&client);return false;}
static void *get_dma_ops(struct device *d){assert(d==&client);return NULL;}
static bool dev_is_dma_coherent(struct device *d){assert(d==&client || d==&provider);return d==&client?coherent:provider_coherent;}

static int of_property_read_u32(struct device_node *n,const char *key,u32 *v){assert(n==&dcp_np && !strcmp(key,"owned,retention-handoff-version"));*v=1;return 0;}
static int of_property_count_u32_elems(struct device_node *n,const char *key){assert(n==&dcp_np && !strcmp(key,"apple,firmware-version"));return 4;}
static int of_property_read_u32_array(struct device_node *n,const char *key,u32 *v,int count){assert(n==&dcp_np && !strcmp(key,"apple,firmware-version") && count==4);u32 fw[]={27,2,98,1};memcpy(v,fw,sizeof(fw));return 0;}
static const void *of_get_property(struct device_node *n,const char *key,int *length){assert(n==&dcp_np && !strcmp(key,"owned,segment-ranges"));*length=32;return segments;}
static int of_parse_phandle_with_args(struct device_node *n,const char *key,const char *cells,int i,struct of_phandle_args *a){assert(n==&dcp_np && !strcmp(key,"iommus") && !strcmp(cells,"#iommu-cells") && !i);*a=(struct of_phandle_args){&provider_np,1,{23}};return 0;}
static void of_node_put(struct device_node *n){(void)n;}
static void *dev_get_drvdata(struct device *d){assert(d==&provider);return &dart;}
static int pm_runtime_resume_and_get(struct device *d){assert(d==&provider && !pm_refs);if(fail_pm)return -EIO;pm_refs++;return 0;}
static void pm_runtime_put(struct device *d){assert(d==&provider && pm_refs==1);pm_refs--;}
static void *kzalloc(size_t n,int f){(void)f;return calloc(1,n);}
static void kfree(void *p){free(p);}
static struct device *get_device(struct device *d){d->refs++;return d;}
static void put_device(struct device *d){assert(d->refs>0);d->refs--;}
static struct page *alloc_pages(int f,int order){(void)f;if(fail_alloc)return NULL;struct page *p=malloc(sizeof(*p));p->bytes=aligned_alloc(OD_PAGE,OD_PAGE<<order);assert(p->bytes);memset(p->bytes,0,OD_PAGE<<order);allocated++;return p;}
static struct page *alloc_page(int f){return alloc_pages(f,0);}
static void __free_pages(struct page *p,int order){(void)order;free(p->bytes);free(p);allocated--;}
static void __free_page(struct page *p){__free_pages(p,0);}
static void *page_address(struct page *p){return p->bytes;}
static u64 page_to_phys(struct page *p){/* Owned synthetic 42-bit addresses. */return 0x10000000000ULL+((uintptr_t)p->bytes&0x3ffffc000ULL);}
static dma_addr_t dma_map_page(struct device *d,struct page *p,unsigned off,u64 n,int direction){assert(d==&client && !off && (n==OD_PAGE || n==4*OD_PAGE || n==8*OD_PAGE || n==128*OD_PAGE) && (direction==1 || direction==2));if(fail_map)return UINT64_MAX;if(direction==DMA_TO_DEVICE)owned_l2=page_address(p);mapped++;return page_to_phys(p);}
static bool dma_mapping_error(struct device *d,dma_addr_t a){assert(d==&client);return a==UINT64_MAX;}
static void dma_unmap_page(struct device *d,dma_addr_t a,u64 n,int direction){(void)a;(void)n;(void)direction;assert(d==&client);mapped--;}
static void dma_sync_single_for_cpu(struct device *d,dma_addr_t a,u64 n,int dir){(void)d;(void)a;assert((n==OD_PAGE && dir==DMA_TO_DEVICE) || (n>=4*OD_PAGE && n<=128*OD_PAGE && dir==2));}
static void dma_sync_single_for_device(struct device *d,dma_addr_t a,u64 n,int dir){dma_sync_single_for_cpu(d,a,n,dir);}
static void *memremap(u64 a,u64 n,int flags){assert(a==declaration.root && n==OD_PAGE && flags==1);root_maps++;return root_page;}
static void memunmap(void *p){assert(p==root_page && root_maps==1);root_maps--;}
static void dma_wmb(void){}
static u64 cmpxchg64_relaxed(volatile u64 *p,u64 expected,u64 value){assert(!expected);if(p==root_page+OD_SLOT)cas_calls++;else {assert(p>=owned_l2 && p<owned_l2+2048);leaf_cas_calls++;}u64 old=*p;if(!old)*p=value;return old;}
static void __module_get(struct module *m){assert(m==&owner);m->refs++;}
static void __set_bit(unsigned bit,unsigned long *map){*map|=1UL<<bit;}
static int apple_dart_t8110_hw_tlb_command(struct apple_dart_stream_map *map,unsigned cmd){assert(map->dart==&dart && map->sidmap[0]==(1UL<<23) && cmd==1 && owner.refs==1);flush_calls++;return fail_flush?-ETIMEDOUT:0;}
static u64 atomic64_read(u64 *p){return *p;}
static int get_cpu(void){return cpu;}
static void put_cpu(void){}
#include "dart-test.inc"
static void setreg(unsigned off,u32 value){memcpy(regs+off,&value,4);}
static void fixture(void)
{
	assert(!allocated && !mapped && !pm_refs && !provider.refs && !client.refs);
	memset(regs,0,sizeof(regs));memset(segments,0,sizeof(segments));memset(root_page,0,sizeof(root_page));
	dart=(struct apple_dart){.dev=&provider,.hw=&hw,.regs=regs,.locked=true,.pgsize=OD_PAGE,.num_streams=32,.oas=42};
	setreg(8,(42U<<24)|(42U<<16)|0x204);setreg(0x200,1);setreg(0x105c,1);
	setreg(0x145c,(u32)((declaration.root>>14)<<2)|1);
	u64 dva=(1ULL<<40)+0x800000;u32 size=OD_PAGE;memcpy(segments+16,&dva,8);memcpy(segments+24,&size,4);
	root_maps=cas_calls=read_calls=flush_calls=owner.refs=leaf_cas_calls=0;owned_l2=NULL;
	fail_pm=fail_alloc=fail_map=fail_flush=ram_busy=cpu=0;coherent=provider_coherent=true;
}
static struct apple_dart_m5_test *prepare(void)
{struct apple_dart_m5_test *test=NULL;assert(!apple_dart_m5_test_prepare(&provider,&client,&owner,&declaration,&test,&admission_stage) && test);return test;}
static void verify_released(void)
{assert(!dart.m5_test && !root_maps && !allocated && !mapped && !pm_refs && !provider.refs && !client.refs && !groups && !locks && !owner.refs);}
int main(void)
{
	for(unsigned mode=0;mode<8;mode++) {
		fixture();struct apple_dart_m5_test *test=NULL;
		if(mode==0)ram_busy=1;if(mode==1)coherent=false;if(mode==2)dart.sid2group[23]=&client;
		if(mode==3)fail_pm=1;if(mode==4)setreg(0x145c,0);if(mode==5)fail_alloc=1;if(mode==6)fail_map=1;if(mode==7)provider_coherent=false;
		assert(apple_dart_m5_test_prepare(&provider,&client,&owner,&declaration,&test,&admission_stage)<0 && !test);
		assert(!root_maps && !cas_calls);verify_released();
	}
	fixture();struct apple_dart_m5_test *test=prepare(),*other=NULL;struct apple_dart_m5_status status;
	assert(!root_maps && !cas_calls && !owner.refs);
	assert(apple_dart_m5_test_prepare(&provider,&client,&owner,&declaration,&other,&admission_stage)==-EBUSY && !other);
	assert(!apple_dart_m5_test_status(test,&status) && !status.published && !status.guard_bad);
	((unsigned char *)page_address(test->allocation))[OD_PAGE]=0x77;/* payload is ignored */
	assert(!apple_dart_m5_test_status(test,&status) && !status.guard_bad);
	((unsigned char *)page_address(test->allocation))[0]=0x11;
	assert(!apple_dart_m5_test_status(test,&status) && status.guard_bad==1);
	assert(!apple_dart_m5_test_release(test));verify_released();
	fixture();test=prepare();cpu=1;
	assert(apple_dart_m5_test_publish(test,&status)==-EXDEV && !cas_calls && !status.published && !root_maps);
	cpu=0;root_page[OD_SLOT]=0xfedcba9876543210ULL;
	assert(apple_dart_m5_test_publish(test,&status)==-EEXIST && cas_calls==1 && !status.published && !root_maps);
	assert(root_page[OD_SLOT]==0xfedcba9876543210ULL && !owner.refs && !flush_calls);
	assert(!apple_dart_m5_test_release(test));verify_released();
	fixture();test=prepare();fail_flush=1;
	assert(apple_dart_m5_test_publish(test,&status)==-ETIMEDOUT && status.published && status.readback && !status.flushed);
	assert(owner.refs==1 && pm_refs==1 && allocated==2 && mapped==2 && root_maps==1 && flush_calls==1);
	assert(apple_dart_m5_test_publish(test,&status)==-EBUSY && cas_calls==1);
	assert(apple_dart_m5_test_release(test)==-EBUSY && allocated==2);
	/* Inert test-only simulated full reset; production exposes NO published cleanup. */
	test->published=0;owner.refs=0;assert(!apple_dart_m5_test_release(test));verify_released();
 fixture();test=prepare();struct apple_dart_m5_buffer view;
 assert(!apple_dart_m5_test_buffer(test,0,&view) && view.capacity==OD_PAGE && !view.published);
 assert(apple_dart_m5_test_buffer(test,1,&view)==-ENOENT);
 assert(apple_dart_m5_test_add_buffer(test,1,&view)==-EPERM && !leaf_cas_calls && !cas_calls);
 assert(!apple_dart_m5_test_publish(test,&status) && status.flushed && cas_calls==1);
 u64 original_leaf=owned_l2[0],root_descriptor=root_page[OD_SLOT];
 assert(apple_dart_m5_test_add_buffer(test,0,&view)==-EINVAL);
 owned_l2[1]=0x77;
 assert(apple_dart_m5_test_add_buffer(test,1,&view)==-EEXIST && allocated==2 && !leaf_cas_calls);
 owned_l2[1]=0;
 fail_alloc=1;assert(apple_dart_m5_test_add_buffer(test,1,&view)==-ENOMEM && allocated==2 && mapped==2);fail_alloc=0;
 fail_map=1;assert(apple_dart_m5_test_add_buffer(test,2,&view)==-EIO && allocated==2 && mapped==2);fail_map=0;
 dart.sid_faults[23]++;assert(apple_dart_m5_test_add_buffer(test,3,&view)==-EIO && allocated==2);dart.sid_faults[23]--;
 ((unsigned char *)page_address(test->allocation))[0]=0;
 assert(apple_dart_m5_test_add_buffer(test,1,&view)==-EIO && allocated==2);
 ((unsigned char *)page_address(test->allocation))[0]=0xa5;
 for(unsigned id=1;id<=3;id++) {
  assert(!apple_dart_m5_test_add_buffer(test,id,&view) && view.published && view.complete);
  assert(view.capacity==apple_dart_m5_profiles[id-1].capacity);
  assert(view.device_dva==(1ULL<<40)+OD_IOVA+apple_dart_m5_profiles[id-1].first_leaf*OD_PAGE);
  assert(apple_dart_m5_test_add_buffer(test,id,&view)==-EEXIST);
  assert(!apple_dart_m5_test_buffer(test,id,&view));
  memset(view.cpu,0x55,view.capacity); /* data payload must remain uninspected */
 }
 assert(cas_calls==1 && leaf_cas_calls==67 && owned_l2[0]==original_leaf && root_page[OD_SLOT]==root_descriptor);
 assert(owned_l2[4]==0 && owned_l2[63]==0 && owned_l2[128]==0 && owner.refs==1);
 assert(!apple_dart_m5_test_status(test,&status) && !status.guard_bad);
 ((unsigned char *)page_address(test->extra[1].pages))[0]=0;
 assert(!apple_dart_m5_test_status(test,&status) && status.guard_bad==1);
 assert(apple_dart_m5_test_release(test)==-EBUSY && allocated==5 && mapped==5);
 for(unsigned i=0;i<3;i++) {
  struct apple_dart_m5_extra *e=&test->extra[i];
  dma_unmap_page(&client,e->dma,OD_PAGE<<apple_dart_m5_profiles[i].order,DMA_BIDIRECTIONAL);
  __free_pages(e->pages,apple_dart_m5_profiles[i].order);memset(e,0,sizeof(*e));
 }
 test->published=0;owner.refs=0;assert(!apple_dart_m5_test_release(test));verify_released();
 fixture();test=prepare();assert(!apple_dart_m5_test_publish(test,&status));fail_flush=1;
 assert(apple_dart_m5_test_add_buffer(test,3,&view)==-ETIMEDOUT && view.published && !view.complete);
 assert(allocated==3 && mapped==3 && owner.refs==1 && cas_calls==1 && leaf_cas_calls==2);
 assert(apple_dart_m5_test_add_buffer(test,3,&view)==-EIO);
 assert(apple_dart_m5_test_add_buffer(test,1,&view)==-EIO && allocated==3);
 dma_unmap_page(&client,test->extra[2].dma,8*OD_PAGE,DMA_BIDIRECTIONAL);
 __free_pages(test->extra[2].pages,3);memset(&test->extra[2],0,sizeof(test->extra[2]));
 test->published=0;owner.refs=0;assert(!apple_dart_m5_test_release(test));verify_released();
	puts("Actual provider: admission refusals/PM+allocation+DMA failure cleanup/no table access; root claim CPU0/occupied refusal; payload ignored/guard detected; flush failure pinned/no release/repeat; three explicit owned buffer profiles/67 new own leaves/no root revisit/guards/failed flush retention PASS");
}
