/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
#include <stdio.h>
typedef uint32_t u32;typedef uint64_t u64;
#define BIT(n) (1U<<(n))
#define APPLE_ASC_MBOX_I2A_CONTROL 0x114
#define APPLE_ASC_MBOX_A2I_CONTROL 0x110
#define APPLE_MBOX_MSG1_MSG UINT32_MAX
#define APPLE_MBOX_POLLED_RX_ENABLED BIT(0)
#define APPLE_MBOX_POLLED_RX_EMPTY BIT(1)
#define APPLE_MBOX_POLLED_TX_FULL BIT(2)
#define READ_ONCE(x) (x)
#define WRITE_ONCE(x,v) ((x)=(v))
#define EXPORT_SYMBOL_GPL(x)
#define FIELD_GET(m,v) ((v)&(m))
#define FIELD_PREP(m,v) ((v)&(m))
#define spin_lock_irqsave(x,f) do{(void)(x);(f)=0;}while(0)
#define spin_unlock_irqrestore(x,f) do{(void)(x);(void)(f);}while(0)
struct device{void *of_node;};
struct apple_mbox_hw{bool has_irq_controls;unsigned i2a_control,a2i_control,control_enable,control_empty,control_full,i2a_recv0,i2a_recv1,a2i_send0,a2i_send1;};
struct apple_mbox_msg{u64 msg0;u32 msg1;};
struct apple_mbox{struct device *dev;const struct apple_mbox_hw *hw;unsigned char *regs;bool active,tx_irq_armed;void *rx,*cookie,*polled_owner;int rx_lock,tx_lock;};
static int locks,pm_refs,reads32,reads64,writes64;static bool target=true,pm_fail;static unsigned char regs[0x1000];
static bool of_device_is_compatible(void *node,const char *compat){(void)node;assert(!strcmp(compat,"apple,t8142-asc-mailbox"));return target;}
static void device_lock(struct device *d){(void)d;assert(!locks);locks++;}
static void device_unlock(struct device *d){(void)d;assert(locks==1);locks--;}
static int pm_runtime_resume_and_get(struct device *d){(void)d;assert(locks);if(pm_fail)return -EIO;pm_refs++;return 0;}
static void pm_runtime_mark_last_busy(struct device *d){(void)d;assert(locks);}
static void pm_runtime_put_autosuspend(struct device *d){(void)d;assert(locks);pm_refs--;}
static u32 readl_relaxed(void *p){u32 v;assert(locks);reads32++;memcpy(&v,p,4);return v;}
static u64 readq_relaxed(void *p){u64 v;assert(locks);reads64++;memcpy(&v,p,8);return v;}
static void writeq_relaxed(u64 v,void *p){assert(locks);assert((unsigned char *)p==regs+0x800 || (unsigned char *)p==regs+0x808);writes64++;memcpy(p,&v,8);}
#include "mailbox-polled.inc"
int main(void)
{
 struct device d={0};struct apple_mbox_hw hw={.i2a_control=0x114,.a2i_control=0x110,.control_enable=1,.control_empty=BIT(17),.control_full=BIT(16),.i2a_recv0=0x830,.i2a_recv1=0x838,.a2i_send0=0x800,.a2i_send1=0x808};
 struct apple_mbox m={.dev=&d,.hw=&hw,.regs=regs};int owner,foreign;u32 status,v;struct apple_mbox_msg msg={.msg0=0x1234,.msg1=7},got;
 target=false;assert(apple_mbox_polled_claim(&m,&owner)==-EINVAL && !pm_refs && !reads32);target=true;
 m.rx=&owner;assert(apple_mbox_polled_claim(&m,&owner)==-EBUSY);m.rx=NULL;
 pm_fail=true;assert(apple_mbox_polled_claim(&m,&owner)==-EIO && !m.polled_owner);pm_fail=false;
 assert(!apple_mbox_polled_claim(&m,&owner) && pm_refs==1);
 assert(apple_mbox_polled_claim(&m,&foreign)==-EBUSY);
 assert(apple_mbox_polled_recv(&m,&foreign,&got)==-EPERM && !reads32);
 v=BIT(17)|1;memcpy(regs+0x114,&v,4);assert(!apple_mbox_polled_status(&m,&owner,&status) && status==3 && reads32==2);
 assert(!apple_mbox_polled_recv(&m,&owner,&got) && reads64==0);
 v=1;memcpy(regs+0x114,&v,4);memcpy(regs+0x830,&msg.msg0,8);u64 word1=UINT64_C(0xffffffff00000007);memcpy(regs+0x838,&word1,8);
 assert(apple_mbox_polled_recv(&m,&owner,&got)==1 && got.msg0==msg.msg0 && got.msg1==7 && reads64==2);
 v=BIT(16);memcpy(regs+0x110,&v,4);assert(apple_mbox_polled_send(&m,&owner,msg)==-EAGAIN && !writes64);
 v=0;memcpy(regs+0x110,&v,4);assert(!apple_mbox_polled_send(&m,&owner,msg) && writes64==2);
 assert(apple_mbox_polled_release(&m,&foreign)==-EPERM && pm_refs==1);
 assert(!apple_mbox_polled_release(&m,&owner) && !pm_refs && !m.polled_owner && !locks);
 puts("Actual provider helper ownership/PM failure/one-message bounds/FULL/no-control-write/release tests PASS");
}
