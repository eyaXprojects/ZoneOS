#include "kernel.h"

char g_brand[49];

void kmain(u32 magic,u32 mb){
  serial_init();
  kprintf("\n=== ZoneOS 0.1 'Aurora' ===\n");
  if(magic!=0x2BADB002){kprintf("bad multiboot magic %x\n",magic);for(;;)hlt();}

  u32 flags=*(u32*)mb;
  if(!(flags&(1<<12)))panic("GRUB did not provide a framebuffer");
  fb_phys=(u32)*(u64*)(mb+88);
  fb_pitch=*(u32*)(mb+96);
  scr_w=*(u32*)(mb+100);scr_h=*(u32*)(mb+104);
  u8 bpp=*(u8*)(mb+108),type=*(u8*)(mb+109);
  if(bpp!=32||type!=1)panic("need 32bpp RGB framebuffer (got bpp=%u type=%u)",bpp,type);
  fb=(u32*)fb_phys;
  kprintf("[fb] %ux%u pitch=%u @ %p\n",scr_w,scr_h,fb_pitch,(void*)fb_phys);
  if(scr_w<640||scr_h<480)panic("resolution too small");

  gdt_install();idt_install();pic_remap();pit_init(1000);sti();
  kprintf("[cpu] GDT/IDT/PIC/PIT online (1 kHz)\n");

  if(!(flags&(1<<6)))panic("no memory map from bootloader");
  pmm_init(*(u32*)(mb+48),*(u32*)(mb+44));
  vmm_init();
  heap_init();
  gfx_init();

  {
    u32 pitch=fb_pitch/4;
    for(u32 y=0;y<scr_h;y++)for(u32 x=0;x<scr_w;x++)fb[y*pitch+x]=0x000000;
    surf_t tmp;tmp.px=fb;tmp.w=(int)pitch;tmp.h=(int)scr_h;
    int cx=(int)scr_w/2, cy=(int)scr_h/2-20;
    int lx=cx-48, ly=cy-48;
    for(int r=0;r<96;r++){
      int f=r*255/95;
      int rr=(10*(255-f))>>8, gg=(132*(255-f)+52*f)>>8, bb=(255*(255-f)+208*f)>>8;
      gfx_fill(&tmp,lx,ly+r,96,1,RGB(rr,gg,bb));
    }
    for(int q=0;q<4;q++){
      int ccx=lx+((q&1)?74:22), ccy=ly+((q&2)?74:22);
      for(int dy=0;dy<22;dy++)for(int dx=0;dx<22;dx++){
        int px_=lx+((q&1)?74+dx:dx), py_=ly+((q&2)?74+dy:dy);
        int ax=px_-ccx, ay=py_-ccy;
        if(ax*ax+ay*ay>22*22) tmp.px[py_*tmp.w+px_]=0x000000;
      }
    }
    gfx_fill(&tmp,lx+20,ly+22,56,12,RGB(255,255,255));
    gfx_fill(&tmp,lx+20,ly+62,56,12,RGB(255,255,255));
    for(int t=0;t<=28;t++)
      gfx_fill(&tmp,lx+64-(44*t)/28,ly+34+t,12,1,RGB(255,255,255));
    gfx_text(&tmp,cx-gfx_tw("ZoneOS",2)/2,cy+62,"ZoneOS",ARGB(255,245,245,247),2);
    gfx_text(&tmp,cx-gfx_tw("0.1 Aurora",1)/2,cy+86,"0.1 Aurora",ARGB(255,120,120,128),1);
  }
  kbd_init();mouse_init();
  rtc_t t;rtc_read(&t);
  kprintf("[rtc] %d-%d-%d %d:%d:%d\n",t.year,t.mon,t.day,t.hour,t.min,t.sec);
  pci_scan();
  char model[41];u32 secs;
  if(ata_probe(model,&secs))kprintf("[ata] %s (%u MiB)\n",model,secs/2048);
  else kprintf("[ata] no device\n");
  net_init();
  cpuid_brand(g_brand);
  ui_init();

  kprintf("[sys] entering event loop - idle uses HLT, rendering is damage-driven\n");
  for(;;){
    u16 ch;while(key_pop(&ch))ui_key(ch);
    mouse_ev_t ev;while(mouse_pop(&ev))ui_mouse(&ev);
    net_poll();
    net_tick(ticks);
    ui_frame(ticks);
    hlt();
  }
}
