#ifndef ZONE_KERNEL_H
#define ZONE_KERNEL_H

typedef unsigned char  u8;  typedef unsigned short u16;
typedef unsigned int   u32; typedef unsigned long long u64;
typedef signed char    i8;  typedef signed short   i16;
typedef signed int     i32; typedef signed long long i64;
#define NULL ((void*)0)

typedef __builtin_va_list va_list;
#define va_start(v,l) __builtin_va_start(v,l)
#define va_end(v)     __builtin_va_end(v)
#define va_arg(v,t)   __builtin_va_arg(v,t)
#define va_copy(d,s)  __builtin_va_copy(d,s)

static inline void outb(u16 p,u8 v){asm volatile("outb %0,%1"::"a"(v),"Nd"(p));}
static inline u8   inb (u16 p){u8 v;asm volatile("inb %1,%0":"=a"(v):"Nd"(p));return v;}
static inline void outw(u16 p,u16 v){asm volatile("outw %0,%1"::"a"(v),"Nd"(p));}
static inline u16  inw (u16 p){u16 v;asm volatile("inw %1,%0":"=a"(v):"Nd"(p));return v;}
static inline void outl(u16 p,u32 v){asm volatile("outl %0,%1"::"a"(v),"Nd"(p));}
static inline u32  inl (u16 p){u32 v;asm volatile("inl %1,%0":"=a"(v):"Nd"(p));return v;}
static inline void insw(u16 p,void*a,u32 n){asm volatile("rep insw":"+D"(a),"+c"(n):"d"(p):"memory");}
static inline void io_wait(void){outb(0x80,0);}
static inline void hlt(void){asm volatile("hlt");}
static inline void cli(void){asm volatile("cli");}
static inline void sti(void){asm volatile("sti");}
static inline u32 bswap32(u32 x){return __builtin_bswap32(x);}
static inline u16 bswap16(u16 x){return __builtin_bswap16(x);}

void *memcpy(void*d,const void*s,u32 n);
void *memset(void*d,int c,u32 n);
void *memmove(void*d,const void*s,u32 n);
int   memcmp(const void*a,const void*b,u32 n);
u32   strlen(const char*s);

extern volatile u32 ticks;
extern u32 *fb; extern u32 fb_phys, fb_pitch, scr_w, scr_h;
void serial_init(void);
int  kvsnprintf(char*buf,int n,const char*fmt,va_list ap);
void kprintf(const char*fmt,...);
void panic(const char*fmt,...);
void gdt_install(void); void idt_install(void);
void pic_remap(void); void irq_mask(int n); void irq_unmask(int n);
void pit_init(u32 hz);
void pmm_init(u32 mmap_addr,u32 mmap_len);
u32  pmm_alloc_page(void); u32 pmm_alloc_pages(u32 n);
void pmm_free_pages(u32 phys,u32 n);
u32  pmm_total_kb(void); u32 pmm_free_kb(void);
void vmm_init(void);
void heap_init(void); void*kmalloc(u32 n); void*kcalloc(u32 n); void kfree(void*p);
void cpuid_brand(char out[49]);
void reboot(void);
void net_set_irqline(int l);

typedef struct { u32 ds,edi,esi,ebp,esp,ebx,edx,ecx,eax,int_no,err,eip,cs,eflags; } regs_t;
void isr_dispatch(regs_t*r);
void gdt_flush(u32); void idt_flush(u32);

#define KEY_LEFT 0x101
#define KEY_RIGHT 0x102
#define KEY_UP   0x103
#define KEY_DOWN 0x104
void kbd_init(void); void kbd_irq(void); int key_pop(u16*ch);
typedef struct { i16 dx,dy; u8 btn; } mouse_ev_t;
void mouse_init(void); void mouse_irq(void); int mouse_pop(mouse_ev_t*ev);
typedef struct { int sec,min,hour,day,mon,year; } rtc_t;
void rtc_read(rtc_t*t);
typedef struct { u8 bus,slot,fn; u16 vendor,device; u8 cls,sub; u32 bar0; u8 irq; } pci_t;
extern pci_t pci_devs[32]; extern int pci_n;
void pci_scan(void); void pci_enable_bm(pci_t*d); u32 pci_cfg(pci_t*d,u8 off);
void pci_cfg_wr(pci_t*d,u8 off,u32 v);
int  ata_probe(char model[41],u32*sectors);
int  ata_read0(u8 buf[512]);

extern int net_ok; extern u8 net_mac[6];
extern u32 net_ip, net_mask, net_gw;
extern u32 net_rx, net_tx;
typedef struct { u32 ip; u8 mac[6]; int valid; } arp_ent_t;
extern arp_ent_t arp_tbl[8];
void net_init(void); void net_irq(void); void net_poll(void); void net_tick(u32 now);
typedef void (*ping_cb_t)(int ok,u32 ms,int seq);
int  net_ping(u32 ip,ping_cb_t cb);
u32  parse_ip(const char*s);

#define RGB(r,g,b)  (((u32)(r)<<16)|((u32)(g)<<8)|(u32)(b))
#define ARGB(a,r,g,b) (((u32)(a)<<24)|RGB(r,g,b))
typedef struct { u32*px; int w,h; } surf_t;
void gfx_init(void);
void gfx_fill(surf_t*s,int x,int y,int w,int h,u32 c);
void gfx_blend(surf_t*s,int x,int y,int w,int h,u32 c);
void gfx_blit(surf_t*d,int dx,int dy,surf_t*s,int sx,int sy,int w,int h,u32 ga);
void gfx_text(surf_t*s,int x,int y,const char*t,u32 c,int scale);
int  gfx_tw(const char*t,int scale);
void gfx_round(surf_t*s,int x,int y,int w,int h,int r,u32 c);
void gfx_circle(surf_t*s,int cx,int cy,int r,u32 c);
void gfx_wallpaper(surf_t*s,int hue);
void gfx_glass(surf_t*s,int x,int y,int w,int h,u32 tint,int r,u32 corn,int rx,int ry,int rw,int rh);
#define CUR_W 12
#define CUR_H 18
void gfx_cursor(u32*dst,int pitch_px,int x,int y);
extern const u8 font8[96][8];

extern int ui_glass, ui_hue, ui_reduce, ui_fps;
void ui_init(void); void ui_frame(u32 now);
void ui_key(u16 ch); void ui_mouse(mouse_ev_t*ev);
void ui_regen_wall(void); void ui_invalidate(void);
void term_print(const char*s);

#endif
