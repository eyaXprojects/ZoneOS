#include "kernel.h"

volatile u32 ticks = 0;
u32 *fb = NULL; u32 fb_phys, fb_pitch, scr_w, scr_h;

void *memcpy(void*d,const void*s,u32 n){u8*dd=d;const u8*ss=s;while(n--)*dd++=*ss++;return d;}
void *memset(void*d,int c,u32 n){u8*dd=d;while(n--)*dd++=(u8)c;return d;}
void *memmove(void*d,const void*s,u32 n){u8*dd=d;const u8*ss=s;
  if(dd<ss){while(n--)*dd++=*ss++;}else{dd+=n;ss+=n;while(n--)*--dd=*--ss;}return d;}
int memcmp(const void*a,const void*b,u32 n){const u8*x=a,*y=b;
  while(n--){if(*x!=*y)return *x-*y;x++;y++;}return 0;}
u32 strlen(const char*s){u32 n=0;while(s[n])n++;return n;}

void serial_init(void){
  outb(0x3F8+1,0x00); outb(0x3F8+3,0x80); outb(0x3F8+0,1); outb(0x3F8+1,0);
  outb(0x3F8+3,0x03); outb(0x3F8+2,0xC7); outb(0x3F8+4,0x0B);
}
static void sputc(char c){while(!(inb(0x3F8+5)&0x20));outb(0x3F8,(u8)c);}
static void sputs(const char*s){while(*s){if(*s=='\n')sputc('\r');sputc(*s++);}}

static void po(char*b,int n,int*i,char c){if(*i<n-1)b[*i]=c;(*i)++;}
static void pnum(char*b,int n,int*i,u32 v,int base,int sign,int width,char pad){
  char t[32];int k=0;int neg=0;
  if(sign&&(i32)v<0){neg=1;v=(u32)(-(i32)v);}
  do{u32 d=v%base;t[k++]=d<10?'0'+d:'a'+d-10;v/=base;}while(v);
  if(neg)t[k++]='-';
  while(k<width)t[k++]=pad;
  while(k)po(b,n,i,t[--k]);
}
int kvsnprintf(char*b,int n,const char*f,va_list ap){
  int i=0;
  for(;*f;f++){
    if(*f!='%'){po(b,n,&i,*f);continue;}
    f++;char pad=' ';int width=0;
    if(*f=='0'){pad='0';f++;}
    while(*f>='0'&&*f<='9'){width=width*10+(*f-'0');f++;}
    switch(*f){
      case 'd':pnum(b,n,&i,va_arg(ap,int),10,1,width,pad);break;
      case 'u':pnum(b,n,&i,va_arg(ap,u32),10,0,width,pad);break;
      case 'x':pnum(b,n,&i,va_arg(ap,u32),16,0,width,pad);break;
      case 'p':po(b,n,&i,'0');po(b,n,&i,'x');pnum(b,n,&i,va_arg(ap,u32),16,0,8,'0');break;
      case 'c':po(b,n,&i,(char)va_arg(ap,int));break;
      case 's':{const char*s=va_arg(ap,const char*);if(!s)s="(null)";
                while(*s)po(b,n,&i,*s++);break;}
      case '%':po(b,n,&i,'%');break;
      case 0: f--; break;
      default:po(b,n,&i,*f);break;
    }
  }
  if(n>0)b[i<n?i:n-1]=0;
  return i;
}
void kprintf(const char*f,...){char b[512];va_list ap;va_start(ap,f);
  kvsnprintf(b,sizeof b,f,ap);va_end(ap);sputs(b);}

static void fbputc(int x,int y,unsigned char c,u32 col){
  if(!fb||c<32||c>127)return;
  const u8*g=font8[c-32];
  u32 pitch=fb_pitch/4;
  for(int r=0;r<8;r++)for(int b=0;b<8;b++)
    if(g[r]&(1<<b)) fb[(y+r)*pitch+x+b]=col;
}
void panic(const char*f,...){
  cli();
  char b[512];va_list ap;va_start(ap,f);kvsnprintf(b,sizeof b,f,ap);va_end(ap);
  kprintf("\n!!! KERNEL PANIC: %s\n",b);
  if(fb){
    u32 pitch=fb_pitch/4;
    for(u32 y=0;y<60;y++)for(u32 x=0;x<scr_w;x++)fb[y*pitch+x]=RGB(160,20,30);
    const char*t="ZoneOS KERNEL PANIC";
    for(int i=0;t[i];i++)fbputc(16+i*8,10,t[i],RGB(255,255,255));
    for(u32 i=0;b[i]&&i<120;i++)fbputc(16+(i%120)*8,34,b[i],RGB(255,230,230));
  }
  for(;;)hlt();
}

static u64 gdt[3];
struct __attribute__((packed)) { u16 limit; u32 base; } gdtr;
static void gdt_gate(int i,u32 base,u32 lim,u8 acc,u8 fl){
  gdt[i]=(lim&0xFFFF)|((u64)(base&0xFFFFFF)<<16)|((u64)acc<<40)|
         ((u64)(fl&0xF)<<52)|((u64)((lim>>16)&0xF)<<48)|((u64)(base>>24)<<56);
}
void gdt_flush(u32); void idt_flush(u32);
void gdt_install(void){
  gdt_gate(0,0,0,0,0); gdt_gate(1,0,0xFFFFF,0x9A,0xC); gdt_gate(2,0,0xFFFFF,0x92,0xC);
  gdtr.limit=sizeof gdt-1; gdtr.base=(u32)gdt; gdt_flush((u32)&gdtr);
}
typedef struct __attribute__((packed)){u16 lo,sel;u8 zero,type;u16 hi;} idt_gate_t;
static idt_gate_t idt[256];
struct __attribute__((packed)){u16 limit;u32 base;} idtr;
extern void isr0(void);extern void isr1(void);extern void isr2(void);extern void isr3(void);
extern void isr4(void);extern void isr5(void);extern void isr6(void);extern void isr7(void);
extern void isr8(void);extern void isr9(void);extern void isr10(void);extern void isr11(void);
extern void isr12(void);extern void isr13(void);extern void isr14(void);extern void isr15(void);
extern void isr16(void);extern void isr17(void);extern void isr18(void);extern void isr19(void);
extern void isr20(void);extern void isr21(void);extern void isr22(void);extern void isr23(void);
extern void isr24(void);extern void isr25(void);extern void isr26(void);extern void isr27(void);
extern void isr28(void);extern void isr29(void);extern void isr30(void);extern void isr31(void);
extern void irq0(void);extern void irq1(void);extern void irq2(void);extern void irq3(void);
extern void irq4(void);extern void irq5(void);extern void irq6(void);extern void irq7(void);
extern void irq8(void);extern void irq9(void);extern void irq10(void);extern void irq11(void);
extern void irq12(void);extern void irq13(void);extern void irq14(void);extern void irq15(void);
static void gate(int n,void(*h)(void)){
  idt[n].lo=(u32)h&0xFFFF;idt[n].sel=8;idt[n].zero=0;idt[n].type=0x8E;idt[n].hi=(u32)h>>16;
}
void idt_install(void){
  void(*es[32])(void)={isr0,isr1,isr2,isr3,isr4,isr5,isr6,isr7,isr8,isr9,isr10,isr11,
    isr12,isr13,isr14,isr15,isr16,isr17,isr18,isr19,isr20,isr21,isr22,isr23,
    isr24,isr25,isr26,isr27,isr28,isr29,isr30,isr31};
  void(*qs[16])(void)={irq0,irq1,irq2,irq3,irq4,irq5,irq6,irq7,irq8,irq9,irq10,irq11,
    irq12,irq13,irq14,irq15};
  for(int i=0;i<32;i++)gate(i,es[i]);
  for(int i=0;i<16;i++)gate(32+i,qs[i]);
  idtr.limit=sizeof idt-1;idtr.base=(u32)idt;idt_flush((u32)&idtr);
}
static u8 mask_m=0xFF,mask_s=0xFF;
void pic_remap(void){
  outb(0x20,0x11);outb(0xA0,0x11);io_wait();
  outb(0x21,0x20);outb(0xA1,0x28);io_wait();
  outb(0x21,4);outb(0xA1,2);io_wait();
  outb(0x21,1);outb(0xA1,1);io_wait();
  outb(0x21,0xFF);outb(0xA1,0xFF);
}
void irq_mask(int n){ if(n<8){mask_m|=1<<n;outb(0x21,mask_m);}
                      else{mask_s|=1<<(n-8);outb(0xA1,mask_s);} }
void irq_unmask(int n){ if(n<8){mask_m&=~(1<<n);outb(0x21,mask_m);}
                        else{mask_s&=~(1<<(n-8));outb(0xA1,mask_s);irq_unmask(2);} }
void pit_init(u32 hz){
  u32 d=1193182/hz; outb(0x43,0x36); outb(0x40,d&0xFF); outb(0x40,d>>8);
  irq_unmask(0);
}
static int net_irq_line=-1;
void net_set_irqline(int l){net_irq_line=l;}
void isr_dispatch(regs_t*r){
  if(r->int_no<32){
    kprintf("EXCEPTION %u err=%x eip=%p eflags=%x\n",r->int_no,r->err,(void*)r->eip,r->eflags);
    panic("CPU exception %u at eip=%p (err=%x)",r->int_no,(void*)r->eip,r->err);
  }
  int irq=r->int_no-32;
  switch(irq){
    case 0: ticks++; break;
    case 1: kbd_irq(); break;
    case 12: mouse_irq(); break;
    default: if(irq==net_irq_line) net_irq(); break;
  }
  if(irq>=8)outb(0xA0,0x20);
  outb(0x20,0x20);
}

extern char end[];
static u32 *bmp; static u32 bmp_words, total_pages, free_pages, total_kb;
static void bset(u32 i){bmp[i>>5]|=1u<<(i&31);}
static void bclr(u32 i){bmp[i>>5]&=~(1u<<(i&31));}
static int  bget(u32 i){return (bmp[i>>5]>>(i&31))&1;}
void pmm_init(u32 mmap_addr,u32 mmap_len){
  u32 max_page=0; total_kb=0;
  for(u32 off=0;off<mmap_len;){
    u32 size=*(u32*)(mmap_addr+off);
    u64 base=*(u64*)(mmap_addr+off+4), len=*(u64*)(mmap_addr+off+12);
    u32 type=*(u32*)(mmap_addr+off+20);
    if(type==1){
      u64 e=base+len;
      if(e>0x100000000ULL)e=0x100000000ULL;
      if(e>base){
        if((e>>12)>max_page)max_page=(u32)(e>>12);
        total_kb+=(u32)((e-base)>>10);
      }
    }
    off+=size+4;
  }
  total_pages=max_page; bmp_words=(max_page+31)/32;
  bmp=(u32*)(((u32)end+4095)&~4095u);
  memset(bmp,0xFF,bmp_words*4);
  for(u32 off=0;off<mmap_len;){
    u32 size=*(u32*)(mmap_addr+off);
    u64 base=*(u64*)(mmap_addr+off+4), len=*(u64*)(mmap_addr+off+12);
    u32 type=*(u32*)(mmap_addr+off+20);
    if(type==1){
      u64 e=base+len; if(e>0x100000000ULL)e=0x100000000ULL;
      u32 p=(u32)((base+4095)>>12), pe=(u32)(e>>12);
      for(;p<pe&&p<total_pages;p++)bclr(p);
    }
    off+=size+4;
  }
  u32 reserved=((u32)bmp+bmp_words*4+4095)>>12;
  for(u32 p=0;p<reserved&&p<total_pages;p++)bset(p);
  u32 f0=fb_phys>>12, f1=(fb_phys+fb_pitch*scr_h+4095)>>12;
  for(u32 p=f0;p<f1&&p<total_pages;p++)bset(p);
  free_pages=0;
  for(u32 w=0;w<bmp_words;w++){u32 v=~bmp[w];while(v){free_pages++;v&=v-1;}}
  kprintf("[pmm] %u MiB usable, %u pages free, bitmap @ %p\n",
          total_kb/1024,free_pages,(void*)bmp);
  if(total_kb<64*1024)panic("ZoneOS needs >= 64 MiB RAM (use -m 256)");
}
u32 pmm_alloc_page(void){
  for(u32 w=0;w<bmp_words;w++)if(bmp[w]!=0xFFFFFFFF){
    u32 b=0;while(bmp[w]&(1u<<b))b++;
    bset(w*32+b);free_pages--;return (w*32+b)<<12;
  }
  panic("out of physical memory");return 0;
}
u32 pmm_alloc_pages(u32 n){
  u32 run=0,start=0;
  for(u32 p=0;p<total_pages;p++){
    if(!bget(p)){if(run==0)start=p;run++;if(run==n){
      for(u32 i=start;i<start+n;i++)bset(i);free_pages-=n;return start<<12;}}
    else run=0;
  }
  panic("out of contiguous physical memory (%u pages)",n);return 0;
}
void pmm_free_pages(u32 phys,u32 n){
  u32 p=phys>>12;for(u32 i=0;i<n;i++){bclr(p+i);free_pages++;}
}
u32 pmm_total_kb(void){return total_kb;}
u32 pmm_free_kb(void){return free_pages*4;}

void vmm_init(void){
  u32 edx;asm volatile("cpuid":"=d"(edx):"a"(1):"ebx","ecx");
  if(!(edx&(1<<3)))panic("CPU lacks PSE (4MiB pages)");
  int has_pat=!!(edx&(1<<16));
  u32 pd=pmm_alloc_page();
  u32*p=(u32*)pd;
  for(int i=0;i<1024;i++)p[i]=((u32)i<<22)|0x83;
  if(has_pat){
    asm volatile("wrmsr"::"c"(0x277),"a"(0x01050406),"d"(0x00050406));
    u32 f0=fb_phys>>22, f1=(fb_phys+fb_pitch*scr_h-1)>>22;
    for(u32 i=f0;i<=f1&&i<1024;i++)p[i]|=0x18;
    kprintf("[vmm] framebuffer mapped write-combining (fast blits)\n");
  }
  asm volatile("mov %%cr4,%%eax; or $0x10,%%eax; mov %%eax,%%cr4\n"
               "mov %0,%%eax; mov %%eax,%%cr3\n"
               "mov %%cr0,%%eax; or $0x80000000,%%eax; mov %%eax,%%cr0"
               ::"r"(pd):"eax","memory");
  kprintf("[vmm] paging enabled (identity, 4MiB pages)\n");
}

typedef struct hdr{u32 size,used;struct hdr*next;} hdr_t;
static hdr_t *heap_head; static u32 heap_base, heap_size;
void heap_init(void){
  heap_size=32*1024*1024;
  heap_base=pmm_alloc_pages(heap_size/4096);
  heap_head=(hdr_t*)heap_base;
  heap_head->size=heap_size-sizeof(hdr_t);heap_head->used=0;heap_head->next=NULL;
  kprintf("[heap] 32 MiB @ %p\n",(void*)heap_base);
}
void *kmalloc(u32 n){
  if(!n)return NULL;
  n=(n+3)&~3u;
  for(hdr_t*h=heap_head;h;h=h->next){
    if(!h->used&&h->size>=n){
      if(h->size>=n+sizeof(hdr_t)+16){
        hdr_t*s=(hdr_t*)((u8*)(h+1)+n);
        s->size=h->size-n-sizeof(hdr_t);s->used=0;s->next=h->next;
        h->size=n;h->next=s;
      }
      h->used=1;return h+1;
    }
  }
  kprintf("[heap] EXHAUSTED alloc %u\n",n);
  return NULL;
}
void *kcalloc(u32 n){void*p=kmalloc(n);if(p)memset(p,0,n);return p;}
void kfree(void*p){
  if(!p)return;
  hdr_t*h=(hdr_t*)p-1;h->used=0;
  for(hdr_t*c=heap_head;c;c=c->next)
    while(!c->used&&c->next&&!c->next->used){
      c->size+=sizeof(hdr_t)+c->next->size;c->next=c->next->next;
    }
}

void cpuid_brand(char out[49]){
  u32 a,b,c,d;
  asm volatile("cpuid":"=a"(a),"=b"(b),"=c"(c),"=d"(d):"a"(0x80000000));
  if(a<0x80000004){memcpy(out,"Generic x86 CPU",16);return;}
  u32*p=(u32*)out;
  for(u32 i=0;i<3;i++)
    asm volatile("cpuid":"=a"(p[i*4]),"=b"(p[i*4+1]),"=c"(p[i*4+2]),"=d"(p[i*4+3])
                 :"a"(0x80000002+i));
  out[48]=0;
}
void reboot(void){
  kprintf("[sys] reboot requested\n");
  u8 good=0x02;while(good&0x02)good=inb(0x64);
  outb(0x64,0xFE);
  asm volatile("lidt 0; int3");
  for(;;)hlt();
}
