#include "kernel.h"

int net_ok=0; u8 net_mac[6];
u32 net_ip, net_mask, net_gw, net_rx, net_tx;
arp_ent_t arp_tbl[8];

static pci_t nic; static u16 io;
static u8 *rxbuf; static u32 rxbuf_phys;
static u8 *txbuf; static u32 txbuf_phys; static int txdesc;
static u16 rx_ptr;

static struct { u16 len; u8 data[1536]; } pring[8];
static volatile u32 ph,pt;

#define R_IDR   0x00
#define R_TSD   0x10
#define R_TSAD  0x20
#define R_RB    0x30
#define R_CR    0x37
#define R_CAPR  0x38
#define R_IMR   0x3C
#define R_ISR   0x3E
#define R_TCR   0x40
#define R_RCR   0x44
#define R_CFG1  0x52

void net_init(void){
  net_ip=(10<<24)|(0<<16)|(2<<8)|15;
  net_mask=0xFFFFFF00; net_gw=(10<<24)|(0<<16)|(2<<8)|2;
  int found=0;
  for(int i=0;i<pci_n;i++)
    if(pci_devs[i].vendor==0x10EC&&pci_devs[i].device==0x8139){nic=pci_devs[i];found=1;break;}
  if(!found){kprintf("[net] no RTL8139 found - networking offline\n");return;}
  pci_enable_bm(&nic);
  io=nic.bar0&~3u;
  outb(io+R_CFG1,0);
  outb(io+R_CR,0x10);
  u32 t0=ticks;while((inb(io+R_CR)&0x10)&&ticks-t0<200);
  for(int i=0;i<6;i++)net_mac[i]=inb(io+R_IDR+i);
  rxbuf_phys=pmm_alloc_pages(17);rxbuf=(u8*)rxbuf_phys;
  txbuf_phys=pmm_alloc_pages(2); txbuf=(u8*)txbuf_phys;
  outl(io+R_RB,rxbuf_phys);
  outl(io+R_RCR,0x0000078E);
  outl(io+R_TCR,0x03000600);
  outw(io+R_CAPR,0xFFF0);
  outw(io+R_IMR,0x0005);
  outb(io+R_CR,0x0C);
  net_set_irqline(nic.irq);
  irq_unmask(nic.irq);
  net_ok=1;
  kprintf("[net] RTL8139 io=%x irq=%d mac=%02x:%02x:%02x:%02x:%02x:%02x\n",
    io,nic.irq,net_mac[0],net_mac[1],net_mac[2],net_mac[3],net_mac[4],net_mac[5]);
}

void net_irq(void){
  if(!net_ok)return;
  u16 st=inw(io+R_ISR);
  outw(io+R_ISR,st);
  if(st&0x01){
    int guard=32;
    while(!(inb(io+R_CR)&0x01)&&guard--){
      u16 len=*(u16*)(rxbuf+rx_ptr+2);
      if(len==0||len>1536+4){rx_ptr=(rx_ptr+4)&0xFFFF;outw(io+R_CAPR,(rx_ptr-16)&0xFFFF);continue;}
      u16 plen=len-4;
      u32 n=(ph+1)&7;
      if(n!=pt&&plen<=1536){
        u32 off=(rx_ptr+4)&0xFFFF;
        u32 first=65536-off; if(first>plen)first=plen;
        memcpy(pring[ph].data,rxbuf+off,first);
        if(plen>first)memcpy(pring[ph].data+first,rxbuf,plen-first);
        pring[ph].len=plen;ph=n;net_rx++;
      }
      rx_ptr=(rx_ptr+len+4+3)&~3;rx_ptr&=0xFFFF;
      outw(io+R_CAPR,(rx_ptr-16)&0xFFFF);
    }
  }
  if(st&0x10)outb(io+R_CR,0x0C);
}

static const u8 bcast[6]={0xFF,0xFF,0xFF,0xFF,0xFF,0xFF};
static void eth_send(const u8 dst[6],u16 type,const u8*payload,u32 len){
  if(!net_ok)return;
  u8 frame[1536];u32 n=0;
  memcpy(frame,dst,6);memcpy(frame+6,net_mac,6);
  frame[12]=type>>8;frame[13]=type&0xFF;n=14;
  if(len>1500)len=1500;
  memcpy(frame+n,payload,len);n+=len;
  while(n<60)frame[n++]=0;
  u32 d=txdesc;txdesc=(txdesc+1)&3;
  u32 t0=ticks;
  while((inl(io+R_TSD+d*4)&0x2000)&&ticks-t0<100);
  memcpy(txbuf+d*2048,frame,n);
  outl(io+R_TSAD+d*4,txbuf_phys+d*2048);
  outl(io+R_TSD+d*4,(0x3F<<16)|n);
  net_tx++;
}
static u16 csum(const u8*p,u32 len){
  u32 s=0;
  for(u32 i=0;i+1<len;i+=2)s+=((u16)p[i]<<8)|p[i+1];
  if(len&1)s+=(u32)p[len-1]<<8;
  while(s>>16)s=(s&0xFFFF)+(s>>16);
  return ~(u16)s;
}
static arp_ent_t *arp_lookup(u32 ip){
  for(int i=0;i<8;i++)if(arp_tbl[i].valid&&arp_tbl[i].ip==ip)return &arp_tbl[i];
  return NULL;
}
static void arp_store(u32 ip,const u8 mac[6]){
  for(int i=0;i<8;i++)if(arp_tbl[i].valid&&arp_tbl[i].ip==ip){memcpy(arp_tbl[i].mac,mac,6);return;}
  for(int i=0;i<8;i++)if(!arp_tbl[i].valid){arp_tbl[i].ip=ip;memcpy(arp_tbl[i].mac,mac,6);arp_tbl[i].valid=1;return;}
  arp_tbl[0].ip=ip;memcpy(arp_tbl[0].mac,mac,6);arp_tbl[0].valid=1;
}
static void arp_request(u32 ip){
  u8 a[28]={0,1,8,0,6,4,0,1};
  memcpy(a+8,net_mac,6);
  a[14]=(net_ip>>24);a[15]=(net_ip>>16)&255;a[16]=(net_ip>>8)&255;a[17]=net_ip&255;
  memset(a+18,0,6);
  a[24]=ip>>24;a[25]=(ip>>16)&255;a[26]=(ip>>8)&255;a[27]=ip&255;
  eth_send(bcast,0x0806,a,28);
}
static u16 ip_id;
static void ip_send(u32 dst,const u8 mac[6],u8 proto,const u8*payload,u32 len){
  u8 p[1520];u32 tot=20+len;
  memset(p,0,20);
  p[0]=0x45;p[2]=tot>>8;p[3]=tot&255;
  p[4]=(ip_id>>8);p[5]=ip_id&255;ip_id++;
  p[8]=64;p[9]=proto;
  p[12]=net_ip>>24;p[13]=(net_ip>>16)&255;p[14]=(net_ip>>8)&255;p[15]=net_ip&255;
  p[16]=dst>>24;p[17]=(dst>>16)&255;p[18]=(dst>>8)&255;p[19]=dst&255;
  u16 c=csum(p,20);p[10]=c>>8;p[11]=c&255;
  memcpy(p+20,payload,len);
  eth_send(mac,0x0800,p,tot);
}
static void icmp_send(u32 dst,const u8 mac[6],u8 type,u16 id,u16 seq,const u8*data,u32 len){
  u8 p[128];
  p[0]=type;p[1]=0;p[2]=0;p[3]=0;
  p[4]=id>>8;p[5]=id&255;p[6]=seq>>8;p[7]=seq&255;
  if(len>120)len=120;
  memcpy(p+8,data,len);
  u16 c=csum(p,8+len);p[2]=c>>8;p[3]=c&255;
  ip_send(dst,mac,1,p,8+len);
}

static struct {
  int active,arp_tries,sent,done; u32 ip,target_last,arp_last;
  u32 sent_at[4]; int answered[4]; ping_cb_t cb;
} ping;
int net_ping(u32 ip,ping_cb_t cb){
  if(ping.active)return 0;
  memset(&ping,0,sizeof ping);
  ping.active=1;ping.ip=ip;ping.cb=cb;
  ping.arp_last=ticks-1000;ping.target_last=ticks-1000;
  return 1;
}
u32 parse_ip(const char*s){
  u32 v=0;int part=0,digits=0;
  for(;;){
    if(*s>='0'&&*s<='9'){part=part*10+(*s-'0');digits++;s++;}
    else{
      if(!digits||part>255)return 0;
      v=(v<<8)|part;part=0;digits=0;
      if(*s=='.'){s++;continue;}
      if(*s==0)return v;
      return 0;
    }
  }
}
void net_tick(u32 now){
  if(!ping.active)return;
  if(ping.ip==net_ip){
    if(now-ping.target_last>=600&&ping.sent<4){
      ping.sent_at[ping.sent]=now;ping.target_last=now;
      if(ping.cb)ping.cb(1,0,ping.sent);
      ping.sent++;
    }
    if(ping.sent>=4)ping.active=0;
    return;
  }
  arp_ent_t*a=arp_lookup(ping.ip);
  if(!a){
    if(now-ping.arp_last>=500){
      ping.arp_last=now;
      if(ping.arp_tries++>=6){if(ping.cb)ping.cb(0,0,-1);ping.active=0;return;}
      arp_request(ping.ip);
    }
    return;
  }
  if(ping.sent<4&&now-ping.target_last>=1000){
    ping.sent_at[ping.sent]=now;ping.target_last=now;
    u8 data[32];for(int i=0;i<32;i++)data[i]='a'+i;
    icmp_send(ping.ip,a->mac,8,0x5A4F,ping.sent,data,32);
    ping.sent++;
  }
  for(int i=0;i<ping.sent;i++)
    if(!ping.answered[i]&&now-ping.sent_at[i]>2000){
      ping.answered[i]=1;ping.done++;
      if(ping.cb)ping.cb(0,0,i);
    }
  if(ping.done>=4)ping.active=0;
}

static void arp_input(const u8*p,u16 len){
  if(len<28)return;
  u16 op=(p[6]<<8)|p[7];
  u32 sip=((u32)p[14]<<24)|((u32)p[15]<<16)|((u32)p[16]<<8)|p[17];
  u32 tip=((u32)p[24]<<24)|((u32)p[25]<<16)|((u32)p[26]<<8)|p[27];
  if(op==1&&tip==net_ip){
    u8 r[28];memcpy(r,p,28);
    r[7]=2;
    memcpy(r+8,net_mac,6);
    r[14]=net_ip>>24;r[15]=(net_ip>>16)&255;r[16]=(net_ip>>8)&255;r[17]=net_ip&255;
    memcpy(r+18,p+8,6);memcpy(r+24,p+14,4);
    eth_send(p+8,0x0806,r,28);
    arp_store(sip,p+8);
  }else if(op==2){
    arp_store(sip,p+8);
  }
}
static void icmp_input(const u8*p,u16 len,u32 src){
  if(len<8)return;
  arp_ent_t*a=arp_lookup(src);
  if(p[0]==8&&a){
    u8 r[128];u16 n=len>128?128:len;
    memcpy(r,p,n);r[0]=0;r[2]=0;r[3]=0;
    u16 c=csum(r,n);r[2]=c>>8;r[3]=c&255;
    ip_send(src,a->mac,1,r,n);
  }else if(p[0]==0&&ping.active){
    u16 id=(p[4]<<8)|p[5],seq=(p[6]<<8)|p[7];
    if(id==0x5A4F&&seq<4&&seq<ping.sent&&!ping.answered[seq]){
      ping.answered[seq]=1;ping.done++;
      if(ping.cb)ping.cb(1,ticks-ping.sent_at[seq],seq);
    }
  }
}
static void ip_input(const u8*p,u16 len){
  if(len<20||(p[0]>>4)!=4)return;
  u32 ihl=(p[0]&15)*4;
  u32 dst=((u32)p[16]<<24)|((u32)p[17]<<16)|((u32)p[18]<<8)|p[19];
  if(dst!=net_ip&&dst!=0xFFFFFFFF)return;
  u32 src=((u32)p[12]<<24)|((u32)p[13]<<16)|((u32)p[14]<<8)|p[15];
  u16 tot=(p[2]<<8)|p[3];if(tot>len)tot=len;
  if(p[9]==1)icmp_input(p+ihl,tot-ihl,src);
}
void net_poll(void){
  while(pt!=ph){
    u8*f=pring[pt].data;u16 len=pring[pt].len;
    pt=(pt+1)&7;
    if(len<14)continue;
    int for_us=memcmp(f,net_mac,6)==0||memcmp(f,bcast,6)==0;
    if(!for_us)continue;
    u16 type=(f[12]<<8)|f[13];
    if(type==0x0806)arp_input(f+14,len-14);
    else if(type==0x0800){
      if(len>=34)arp_store(((u32)f[26]<<24)|((u32)f[27]<<16)|((u32)f[28]<<8)|f[29],f+6);
      ip_input(f+14,len-14);
    }
  }
}
