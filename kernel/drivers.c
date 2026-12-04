#include "kernel.h"

static const u8 map_lo[128]={
0,27,'1','2','3','4','5','6','7','8','9','0','-','=',8,9,
'q','w','e','r','t','y','u','i','o','p','[',']','\n',0,'a','s',
'd','f','g','h','j','k','l',';','\'','`',0,'\\','z','x','c','v',
'b','n','m',',','.','/',0,'*',0,' ',0,0,0,0,0,0,
0,0,0,0,0,0,0,'7','8','9','-','4','5','6','+','1',
'2','3','0','.',0,0,0,0,0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
static const u8 map_hi[128]={
0,27,'!','@','#','$','%','^','&','*','(',')','_','+',8,9,
'Q','W','E','R','T','Y','U','I','O','P','{','}','\n',0,'A','S',
'D','F','G','H','J','K','L',':','"','~',0,'|','Z','X','C','V',
'B','N','M','<','>','?',0,'*',0,' ',0,0,0,0,0,0,
0,0,0,0,0,0,0,'7','8','9','-','4','5','6','+','1',
'2','3','0','.',0,0,0,0,0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
static volatile u16 kring[64]; static volatile u32 kh,kt;
static int shift,caps,ctrl,e0;
static void kpush(u16 c){u32 n=(kh+1)&63;if(n!=kt){kring[kh]=c;kh=n;}}
int key_pop(u16*ch){if(kt==kh)return 0;*ch=kring[kt];kt=(kt+1)&63;return 1;}
void kbd_irq(void){
  u8 sc=inb(0x60);
  if(sc==0xE0){e0=1;return;}
  int rel=sc&0x80;u8 code=sc&0x7F;
  if(e0){e0=0;
    if(!rel){
      if(code==0x48)kpush(KEY_UP);else if(code==0x50)kpush(KEY_DOWN);
      else if(code==0x4B)kpush(KEY_LEFT);else if(code==0x4D)kpush(KEY_RIGHT);
      else if(code==0x1C)kpush('\n');else if(code==0x35)kpush('/');
    }
    return;
  }
  if(code==0x2A||code==0x36){shift=!rel;return;}
  if(code==0x1D){ctrl=!rel;return;}
  if(code==0x3A){if(!rel)caps=!caps;return;}
  if(rel||code>=128)return;
  u8 c=(shift?map_hi:map_lo)[code];
  if(!c)return;
  if(caps&&c>='a'&&c<='z')c-=32;
  else if(caps&&c>='A'&&c<='Z')c+=32;
  if(ctrl&&((c>='a'&&c<='z')||(c>='A'&&c<='Z')))c=(c|32)-'a'+1;
  kpush(c);
}
void kbd_init(void){while(inb(0x64)&1)inb(0x60);}

static volatile mouse_ev_t mring[256]; static volatile u32 mh,mt;
static u8 cyc,pkt[3];
static int ps2_ib(void){u32 t=ticks;while(inb(0x64)&2){if(ticks-t>100)return 0;}return 1;}
static int ps2_ob(void){u32 t=ticks;while(!(inb(0x64)&1)){if(ticks-t>100)return 0;}return 1;}
static void ps2w(u8 v){if(ps2_ib())outb(0x60,v);}
static void ps2c(u8 v){if(ps2_ib())outb(0x64,v);}
static u8 ps2r(void){if(!ps2_ob())return 0xFF;return inb(0x60);}
static u8 mouse_cmd(u8 c){ps2c(0xD4);ps2w(c);return ps2r();}
void mouse_init(void){
  ps2c(0xA8);
  ps2c(0x20);u8 cfg=ps2r();cfg|=2;cfg&=~0x20;
  ps2c(0x60);ps2w(cfg);
  while(inb(0x64)&1)inb(0x60);
  if(mouse_cmd(0xF6)!=0xFA||mouse_cmd(0xF4)!=0xFA){
    kprintf("[mouse] no ACK - mouse disabled\n");
    while(inb(0x64)&1)inb(0x60);
    irq_unmask(1);
    return;
  }
  while(inb(0x64)&1)inb(0x60);
  irq_unmask(1);irq_unmask(12);
  kprintf("[mouse] PS/2 enabled\n");
}
void mouse_irq(void){
  u8 b=inb(0x60);
  if(cyc==0&&!(b&0x08))return;
  pkt[cyc++]=b;
  if(cyc<3)return;
  cyc=0;
  if(pkt[0]&0xC0)return;
  i16 dx=pkt[1]-((pkt[0]&0x10)?256:0);
  i16 dy=pkt[2]-((pkt[0]&0x20)?256:0);
  u32 n=(mh+1)&255;
  if(n!=mt){mring[mh].dx=dx;mring[mh].dy=-dy;mring[mh].btn=pkt[0]&7;mh=n;}
}
int mouse_pop(mouse_ev_t*ev){if(mt==mh)return 0;*ev=mring[mt];mt=(mt+1)&255;return 1;}

static u8 cmos(u8 r){outb(0x70,r);return inb(0x71);}
static int bcd(u8 v){return (v>>4)*10+(v&15);}
void rtc_read(rtc_t*t){
  while(cmos(0x0A)&0x80);
  u8 s=cmos(0),m=cmos(2),h=cmos(4),d=cmos(7),mo=cmos(8),y=cmos(9);
  u8 b=cmos(0x0B);
  if(!(b&4)){s=bcd(s);m=bcd(m);h=bcd(h&0x7F);d=bcd(d);mo=bcd(mo);y=bcd(y);}
  if(!(b&2)&&(h&0x80))h=((h&0x7F)+12)%24;
  t->sec=s;t->min=m;t->hour=h;t->day=d;t->mon=mo;t->year=2000+y;
}

pci_t pci_devs[32]; int pci_n;
static u32 cfg_rd(u8 bus,u8 slot,u8 fn,u8 off){
  outl(0xCF8,0x80000000u|((u32)bus<<16)|((u32)slot<<11)|((u32)fn<<8)|(off&0xFC));
  return inl(0xCFC);
}
static void cfg_wr(u8 bus,u8 slot,u8 fn,u8 off,u32 v){
  outl(0xCF8,0x80000000u|((u32)bus<<16)|((u32)slot<<11)|((u32)fn<<8)|(off&0xFC));
  outl(0xCFC,v);
}
u32 pci_cfg(pci_t*d,u8 off){return cfg_rd(d->bus,d->slot,d->fn,off);}
void pci_cfg_wr(pci_t*d,u8 off,u32 v){cfg_wr(d->bus,d->slot,d->fn,off,v);}
void pci_enable_bm(pci_t*d){pci_cfg_wr(d,4,pci_cfg(d,4)|0x0005);}
void pci_scan(void){
  pci_n=0;
  for(u32 bus=0;bus<256&&pci_n<32;bus++)
    for(u8 slot=0;slot<32&&pci_n<32;slot++){
      u32 v=cfg_rd(bus,slot,0,0);
      if((v&0xFFFF)==0xFFFF)continue;
      u8 hdr=(cfg_rd(bus,slot,0,0x0C)>>16)&0xFF;
      int fns=(hdr&0x80)?8:1;
      for(u8 fn=0;fn<fns&&pci_n<32;fn++){
        v=cfg_rd(bus,slot,fn,0);
        if((v&0xFFFF)==0xFFFF)continue;
        pci_t*d=&pci_devs[pci_n++];
        d->bus=bus;d->slot=slot;d->fn=fn;
        d->vendor=v&0xFFFF;d->device=v>>16;
        u32 c=cfg_rd(bus,slot,fn,8);d->cls=c>>24;d->sub=(c>>16)&0xFF;
        d->bar0=cfg_rd(bus,slot,fn,0x10);
        d->irq=cfg_rd(bus,slot,fn,0x3C)&0xFF;
      }
    }
  kprintf("[pci] %d devices\n",pci_n);
}

static int ata_wait(int bit,int set,u32 timeout){
  u32 t0=ticks;
  for(;;){
    u8 s=inb(0x1F7);
    if(!(s&0x80)&&((s&bit)?1:0)==set)return 1;
    if(ticks-t0>timeout)return 0;
  }
}
int ata_probe(char model[41],u32*sectors){
  outb(0x1F6,0xA0);
  outb(0x1F2,0);outb(0x1F3,0);outb(0x1F4,0);outb(0x1F5,0);
  outb(0x1F7,0xEC);
  u8 s=inb(0x1F7);
  if(s==0||s==0xFF)return 0;
  if(!ata_wait(0x88,1,1000))return 0;
  u16 id[256];insw(0x1F0,id,256);
  for(int i=0;i<20;i++){model[i*2]=id[27+i]>>8;model[i*2+1]=id[27+i]&0xFF;}
  model[40]=0;
  for(int i=39;i>=0&&model[i]==' ';i--)model[i]=0;
  *sectors=((u32)id[61]<<16)|id[60];
  return 1;
}
int ata_read0(u8 buf[512]){
  outb(0x1F6,0xE0);
  outb(0x1F2,1);outb(0x1F3,0);outb(0x1F4,0);outb(0x1F5,0);
  outb(0x1F7,0x20);
  if(!ata_wait(0x88,1,1000))return 0;
  insw(0x1F0,buf,256);
  return 1;
}
