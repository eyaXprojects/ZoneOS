#include "kernel.h"

#define MENU_H 28
#define DOCK_H 64
#define TITLE_H 28
#define MARGIN 14
#define MAXW 24
#define MAXD 64

int ui_glass=1, ui_hue=0, ui_reduce=0, ui_fps=0;
extern char g_brand[49];

static surf_t back, wall;
static int damage_n; static struct{int x,y,w,h;} dmg[MAXD];
static int mx,my,mbtn;
static int cur_saved,cur_x,cur_y; static u32 cur_under[CUR_W*CUR_H];
static u32 boot_fade_start; static int boot_fade=0;
static u32 frames,fps_val,fps_last,last_present;

static void damage(int x,int y,int w,int h){
  if(w<=0||h<=0)return;
  if(damage_n>=MAXD){dmg[0].x=0;dmg[0].y=0;dmg[0].w=scr_w;dmg[0].h=scr_h;damage_n=1;return;}
  dmg[damage_n].x=x;dmg[damage_n].y=y;dmg[damage_n].w=w;dmg[damage_n].h=h;damage_n++;
}
void ui_invalidate(void){damage(0,0,scr_w,scr_h);}
static void merge_damage(void){
  for(int i=0;i<damage_n;i++)for(int j=i+1;j<damage_n;j++){
    int ax=dmg[i].x,ay=dmg[i].y,aw=dmg[i].w,ah=dmg[i].h;
    int bx=dmg[j].x,by=dmg[j].y,bw=dmg[j].w,bh=dmg[j].h;
    if(ax<bx+bw&&bx<ax+aw&&ay<by+bh&&by<ay+ah){
      int x=ax<bx?ax:bx,y=ay<by?ay:by;
      int r=(ax+aw>bx+bw?ax+aw:bx+bw),b=(ay+ah>by+bh?ay+ah:by+bh);
      dmg[i].x=x;dmg[i].y=y;dmg[i].w=r-x;dmg[i].h=b-y;
      dmg[j]=dmg[--damage_n];j--;
    }
  }
}

enum { APP_NONE, APP_TERM, APP_CALC, APP_NOTES, APP_SET, APP_ABOUT };
enum { WF_APP=1, WF_MENU=2, WF_DOCK=4, WF_POP=8, WF_GLASSFULL=16, WF_NOTITLE=32 };
typedef struct win win_t;
struct win {
  int used,id,app,flags;
  int x,y,w,h;
  surf_t s;
  char title[32];
  int alpha,hidden;
  int gx,gy,gw,gh;
  int gr;u32 gc;
  int anim; u32 at0,adur; int fx,fy,tx,ty,fa,ta;
  int rx,ry,rw,rh;
  int lx,ly;
  int maximized,can_max;
  void(*key)(win_t*,u16);void(*click)(win_t*,int,int);
  void(*frame)(win_t*,u32);void(*resize)(win_t*);
};
static win_t wins[MAXW]; static u8 z[MAXW]; static int zn;
static int focus_id=-1,drag_id=-1,drag_ox,drag_oy,capture_id=-1;
static int hover_traffic=-1,hover_dock=-1,hover_menu=-1,hover_pop=-1;
static win_t*W(int id){return (id>=0&&id<MAXW&&wins[id].used)?&wins[id]:NULL;}
static int is_special(win_t*w){return w->flags&(WF_MENU|WF_DOCK|WF_POP);}

static void surf_alloc(surf_t*s,int w,int h){s->w=w;s->h=h;s->px=kcalloc(w*h*4);}
static void paint_title(win_t*w);static void win_paint_base(win_t*w);

static int win_create(int app,const char*title,int x,int y,int w,int h,int flags){
  int id=-1;for(int i=0;i<MAXW;i++)if(!wins[i].used){id=i;break;}
  if(id<0)return -1;
  win_t*wn=&wins[id];memset(wn,0,sizeof*wn);
  wn->used=1;wn->id=id;wn->app=app;wn->flags=flags;
  wn->x=x;wn->y=y;wn->w=w;wn->h=h;wn->alpha=255;
  for(u32 i=0;title[i]&&i<31;i++)wn->title[i]=title[i];
  surf_alloc(&wn->s,w+2*MARGIN,h+2*MARGIN);
  wn->gx=0;wn->gy=0;wn->gw=w;wn->gh=h;
  wn->lx=x;wn->ly=y;
  if(!(flags&(WF_GLASSFULL|WF_NOTITLE)))win_paint_base(wn);
  int pos=zn;
  if(!is_special(wn))for(int i=0;i<zn;i++)if(is_special(W(z[i]))){pos=i;break;}
  for(int i=zn;i>pos;i--)z[i]=z[i-1];
  z[pos]=id;zn++;
  return id;
}
static void win_remove(int id){
  win_t*w=W(id);if(!w)return;
  kfree(w->s.px);w->used=0;
  for(int i=0;i<zn;i++)if(z[i]==id){for(int j=i;j<zn-1;j++)z[j]=z[j+1];zn--;break;}
  if(focus_id==id)focus_id=-1;
  if(drag_id==id)drag_id=-1;
  if(capture_id==id)capture_id=-1;
}
static void win_damage(win_t*w){damage(w->x-MARGIN,w->y-MARGIN,w->w+2*MARGIN,w->h+2*MARGIN);}
static void win_raise(int id){
  win_t*w=W(id);if(!w||is_special(w))return;
  int i;for(i=0;i<zn;i++)if(z[i]==id)break;
  for(;i<zn-1;i++)z[i]=z[i+1];z[zn-1]=id;
  int old=focus_id;focus_id=id;
  if(W(old))paint_title(W(old));
  paint_title(w);
  win_damage(w);
}
static void anim_start(win_t*w,int fx,int fy,int fa,int tx,int ty,int ta,u32 dur,int kind){
  if(ui_reduce)dur=1;
  w->anim=kind;w->at0=ticks;w->adur=dur;
  w->fx=fx;w->fy=fy;w->fa=fa;w->tx=tx;w->ty=ty;w->ta=ta;
}
static int ease(u32 p){if(p>1000)p=1000;int q=1000-(int)p;return 1000-(q*q*q/1000000);}

static void paint_title(win_t*w){
  surf_t*s=&w->s;int W_=s->w;
  for(int y=0;y<MARGIN+TITLE_H;y++)memset(s->px+y*W_,0,(u32)W_*4);
  for(int y=0;y<MARGIN;y++)for(int x=0;x<W_;x++){
    int dx=0,dy=MARGIN-y;
    if(x<MARGIN)dx=MARGIN-x;else if(x>=W_-MARGIN)dx=x-(W_-MARGIN-1);
    int d=dx>dy?dx:dy;
    if(d>0){int a=60*(MARGIN-d)*(MARGIN-d)/(MARGIN*MARGIN);
      s->px[y*W_+x]=ARGB(a,0,0,0);}
  }
  int foc=(focus_id==w->id);
  u32 tc=foc?ARGB(255,58,58,60):ARGB(255,150,150,155);
  int tw=gfx_tw(w->title,1);
  gfx_text(s,MARGIN+(w->w-tw)/2,MARGIN+7,w->title,tc,1);
  u32 cols[3]={RGB(255,95,87),RGB(254,188,46),RGB(40,200,64)};
  for(int i=0;i<3;i++){
    u32 c=foc?cols[i]:RGB(200,200,204);
    if(i==2&&!w->can_max&&foc)c=RGB(210,210,214);
    gfx_circle(s,MARGIN+16+i*20,MARGIN+14,6,ARGB(255,(c>>16)&255,(c>>8)&255,c&255));
  }
  if(foc&&hover_traffic>=0&&hover_traffic<3){
    static const char gl[3]={'x','-','+'};
    char t2[2]={gl[hover_traffic],0};
    gfx_text(s,MARGIN+13+hover_traffic*20,MARGIN+11,t2,ARGB(200,40,20,10),1);
  }
}
static void win_paint_base(win_t*w){
  surf_t*s=&w->s;int W_=s->w,H_=s->h;
  memset(s->px,0,(u32)W_*H_*4);
  for(int y=0;y<H_;y++)for(int x=0;x<W_;x++){
    int dx=0,dy=0;
    if(x<MARGIN)dx=MARGIN-x;else if(x>=W_-MARGIN)dx=x-(W_-MARGIN-1);
    if(y<MARGIN)dy=MARGIN-y;else if(y>=H_-MARGIN)dy=y-(H_-MARGIN-1);
    int d=dx>dy?dx:dy;
    if(d>0){int a=60*(MARGIN-d)*(MARGIN-d)/(MARGIN*MARGIN);
      s->px[y*W_+x]=ARGB(a,0,0,0);}
  }
  gfx_round(s,MARGIN,MARGIN,w->w,w->h,10,ARGB(255,246,246,248));
  gfx_round(s,MARGIN,MARGIN,w->w,1,10,ARGB(60,0,0,0));
  paint_title(w);
}
static void compose_rect(int rx,int ry,int rw,int rh){
  if(rx<0){rw+=rx;rx=0;}if(ry<0){rh+=ry;ry=0;}
  if(rx+rw>(int)scr_w)rw=scr_w-rx;if(ry+rh>(int)scr_h)rh=scr_h-ry;
  if(rw<=0||rh<=0)return;
  for(int j=0;j<rh;j++)
    memcpy(back.px+(ry+j)*back.w+rx,wall.px+(ry+j)*wall.w+rx,rw*4);
  u32 fade=255;
  if(boot_fade<255)fade=boot_fade;
  for(int zi=0;zi<zn;zi++){
    win_t*w=W(z[zi]);if(!w||w->hidden||!w->alpha)continue;
    int wx=w->x-MARGIN,wy=w->y-MARGIN;
    int ix=rx>wx?rx:wx,iy=ry>wy?ry:wy;
    int ir=(rx+rw<wx+w->s.w?rx+rw:wx+w->s.w),ib=(ry+rh<wy+w->s.h?ry+rh:wy+w->s.h);
    if(ir<=ix||ib<=iy)continue;
    u32 ga=(w->alpha*fade)/255;
    if(w->flags&WF_GLASSFULL){
      int gx=w->x+w->gx,gy=w->y+w->gy;
      int cx=rx>gx?rx:gx,cy=ry>gy?ry:gy;
      int cr=(rx+rw<gx+w->gw?rx+rw:gx+w->gw),cb=(ry+rh<gy+w->gh?ry+rh:gy+w->gh);
      if(cr>cx&&cb>cy){
        u32 tn=ui_glass?ARGB(100,250,250,252):ARGB(230,240,240,244);
        gfx_glass(&back,cx,cy,cr-cx,cb-cy,tn,w->gr,w->gc,w->x+w->gx,w->y+w->gy,w->gw,w->gh);
      }
      gfx_blit(&back,ix,iy,&w->s,ix-wx,iy-wy,ir-ix,ib-iy,ga);
    }else if(w->flags&WF_NOTITLE){
      gfx_blit(&back,ix,iy,&w->s,ix-wx,iy-wy,ir-ix,ib-iy,ga);
    }else{
      int split=w->y+TITLE_H;
      if(ib>split){
        int by=iy>split?iy:split;
        gfx_blit(&back,ix,by,&w->s,ix-wx,by-wy,ir-ix,ib-by,ga);
      }
      int cx=rx>w->x?rx:w->x,cy=ry>w->y?ry:w->y;
      int cr=(rx+rw<w->x+w->w?rx+rw:w->x+w->w),cb=(ry+rh<split?ry+rh:split);
      if(cr>cx&&cb>cy){
        u32 tn=ui_glass?ARGB(100,248,248,250):ARGB(235,242,242,245);
        gfx_glass(&back,cx,cy,cr-cx,cb-cy,tn,10,3,w->x,w->y,w->w,TITLE_H);
      }
      if(iy<split){
        int te=ib<split?ib:split;
        gfx_blit(&back,ix,iy,&w->s,ix-wx,iy-wy,ir-ix,te-iy,ga);
      }
    }
  }
  if(fade<255)gfx_blend(&back,rx,ry,rw,rh,ARGB(255-fade,8,8,12));
}
static void present_rect(int rx,int ry,int rw,int rh){
  if(rx<0){rw+=rx;rx=0;}if(ry<0){rh+=ry;ry=0;}
  if(rx+rw>(int)scr_w)rw=scr_w-rx;if(ry+rh>(int)scr_h)rh=scr_h-ry;
  if(rw<=0||rh<=0)return;
  u32 pitch=fb_pitch/4;
  for(int j=0;j<rh;j++)
    memcpy(fb+(ry+j)*pitch+rx,back.px+(ry+j)*back.w+rx,rw*4);
}
static void cursor_refresh(void){
  if(mx+CUR_W>(int)scr_w||my+CUR_H>(int)scr_h)return;
  for(int j=0;j<CUR_H;j++)
    memcpy(cur_under+j*CUR_W,back.px+(my+j)*back.w+mx,CUR_W*4);
  cur_x=mx;cur_y=my;cur_saved=1;
  gfx_cursor(fb,(int)(fb_pitch/4),mx,my);
}
static void cursor_restore(void){
  if(!cur_saved)return;
  u32 pitch=fb_pitch/4;
  for(int j=0;j<CUR_H;j++)
    memcpy(fb+(cur_y+j)*pitch+cur_x,cur_under+j*CUR_W,CUR_W*4);
  cur_saved=0;
}
static void cursor_move(void){cursor_restore();cursor_refresh();}

static int blink_on=1; static u32 blink_last;
static int content_x(win_t*w){(void)w;return MARGIN+10;}
static int content_y(win_t*w){(void)w;return MARGIN+TITLE_H+8;}
static int content_w(win_t*w){return w->w-20;}
static int content_h(win_t*w){return w->h-TITLE_H-16;}

/* ===== Terminal ===== */
static int term_id=-1;
static struct { char line[128][96]; int nlines; char in[96]; int inlen; } T;
static void term_scroll(const char*s){
  int cols=45;
  win_t*w=W(term_id);
  if(w)cols=(content_w(w)-8)/8;
  if(cols>95)cols=95;
  while(*s){
    char tmp[96];int n=0;
    while(s[n]&&s[n]!='\n'&&n<cols){tmp[n]=s[n];n++;}
    tmp[n]=0;
    if(T.nlines<128){for(int i=0;i<96;i++)T.line[T.nlines][i]=tmp[i];T.nlines++;}
    else{for(int i=0;i<127;i++)memcpy(T.line[i],T.line[i+1],96);
         memcpy(T.line[127],tmp,96);}
    s+=n;
    if(*s=='\n')s++;
    else if(!*s)break;
  }
}
static void term_printf(const char*f,...){
  char b[256];va_list ap;va_start(ap,f);kvsnprintf(b,sizeof b,f,ap);va_end(ap);
  term_scroll(b);
}
static void term_draw(win_t*w);
void term_print(const char*s){term_scroll(s);win_t*w=W(term_id);if(w)term_draw(w);}
static void term_draw(win_t*w){
  int cx=content_x(w),cy=content_y(w),cw=content_w(w),ch=content_h(w);
  gfx_fill(&w->s,MARGIN,MARGIN+TITLE_H,w->w,w->h-TITLE_H,RGB(24,24,34));
  int cols=(cw-8)/8,rows=(ch-8)/8;
  if(cols>95)cols=95;
  int total=T.nlines+1;
  int start=total>rows?total-rows:0;
  for(int r=0;r<rows;r++){
    int li=start+r;
    if(li<T.nlines)
      gfx_text(&w->s,cx,cy+r*8,T.line[li],ARGB(255,225,225,235),1);
    else if(li==T.nlines){
      gfx_text(&w->s,cx,cy+r*8,"zone:~ $",ARGB(255,122,162,247),1);
      gfx_text(&w->s,cx+8*8,cy+r*8,T.in,ARGB(255,225,225,235),1);
      if(blink_on&&focus_id==w->id)
        gfx_fill(&w->s,cx+64+T.inlen*8,cy+r*8,7,8,RGB(122,162,247));
    }
  }
  win_damage(w);
}
static void cmd_exec(char*line);
static void term_key(win_t*w,u16 k){
  if(k=='\n'){
    term_printf("zone:~ $ %s",T.in);
    T.in[T.inlen]=0;
    char tmp[96];memcpy(tmp,T.in,96);
    T.inlen=0;T.in[0]=0;
    cmd_exec(tmp);
  }else if(k==8){if(T.inlen>0)T.in[--T.inlen]=0;}
  else if(k==3){T.inlen=0;T.in[0]=0;term_scroll("^C");}
  else if((k>=32&&k<127)&&T.inlen<90){T.in[T.inlen++]=k;T.in[T.inlen]=0;}
  term_draw(w);
}
static void ping_out(int ok,u32 ms,int seq){
  if(!W(term_id))return;
  if(seq<0)term_scroll("ping: cannot resolve host (ARP failed)");
  else if(ok)term_printf("64 bytes: icmp_seq=%d time=%u ms",seq,ms);
  else term_printf("Request timeout for icmp_seq %d",seq);
  term_draw(W(term_id));
}
static void cmd_exec(char*l){
  char*argv[8];int argc=0;
  char*p=l;
  while(*p){while(*p==' ')*p++=0;if(!*p)break;
    if(argc<8)argv[argc++]=p;while(*p&&*p!=' ')p++;}
  if(!argc)return;
  char*c=argv[0];
  if(!memcmp(c,"help",5))term_scroll(
    "commands: help clear echo mem uptime lspci ifconfig arp ping disk\n"
    "          glass hue win about reboot");
  else if(!memcmp(c,"clear",6)){T.nlines=0;}
  else if(!memcmp(c,"echo",5)){for(int i=1;i<argc;i++)term_scroll(argv[i]);}
  else if(!memcmp(c,"mem",4)){
    term_printf("physical: %u MiB total, %u MiB free",pmm_total_kb()/1024,pmm_free_kb()/1024);
    term_scroll("heap: 32 MiB kernel allocator");
  }
  else if(!memcmp(c,"uptime",7)){
    u32 s=ticks/1000;term_printf("up %u min %u sec (%u ms ticks)",s/60,s%60,ticks);
  }
  else if(!memcmp(c,"lspci",6)){
    for(int i=0;i<pci_n;i++)
      term_printf("%02x:%02x.%d %04x:%04x class %02x%02x",
        pci_devs[i].bus,pci_devs[i].slot,pci_devs[i].fn,
        pci_devs[i].vendor,pci_devs[i].device,pci_devs[i].cls,pci_devs[i].sub);
  }
  else if(!memcmp(c,"ifconfig",9)){
    if(!net_ok){term_scroll("net0: offline (no RTL8139)");return;}
    term_printf("net0: %u.%u.%u.%u mask 255.255.255.0 gw 10.0.2.2",
      net_ip>>24,(net_ip>>16)&255,(net_ip>>8)&255,net_ip&255);
    term_printf("      mac %02x:%02x:%02x:%02x:%02x:%02x  rx %u  tx %u",
      net_mac[0],net_mac[1],net_mac[2],net_mac[3],net_mac[4],net_mac[5],net_rx,net_tx);
  }
  else if(!memcmp(c,"arp",4)){
    int any=0;
    for(int i=0;i<8;i++)if(arp_tbl[i].valid){any=1;
      term_printf("%u.%u.%u.%u at %02x:%02x:%02x:%02x:%02x:%02x",
        arp_tbl[i].ip>>24,(arp_tbl[i].ip>>16)&255,(arp_tbl[i].ip>>8)&255,arp_tbl[i].ip&255,
        arp_tbl[i].mac[0],arp_tbl[i].mac[1],arp_tbl[i].mac[2],
        arp_tbl[i].mac[3],arp_tbl[i].mac[4],arp_tbl[i].mac[5]);}
    if(!any)term_scroll("arp: empty");
  }
  else if(!memcmp(c,"ping",5)){
    if(argc<2){term_scroll("usage: ping <ip>   (try 10.0.2.15 or 10.0.2.2)");return;}
    u32 ip=parse_ip(argv[1]);
    if(!ip){term_scroll("ping: bad address");return;}
    if(!net_ok&&ip!=net_ip){term_scroll("ping: network offline");return;}
    term_printf("PING %s: 4 x 32 bytes",argv[1]);
    if(!net_ping(ip,ping_out))term_scroll("ping: already running");
  }
  else if(!memcmp(c,"disk",5)){
    char model[41];u32 secs;
    if(!ata_probe(model,&secs)){term_scroll("disk: no ATA device");return;}
    term_printf("ata0: %s, %u MiB",model,secs/2048);
    u8 buf[512];
    if(ata_read0(buf)){
      char hex[80];
      for(int r=0;r<4;r++){
        int o=0;
        for(int i=0;i<16;i++){u8 v=buf[r*16+i];
          hex[o++]="0123456789abcdef"[v>>4];hex[o++]="0123456789abcdef"[v&15];hex[o++]=' ';}
        hex[o]=0;term_scroll(hex);
      }
    }
  }
  else if(!memcmp(c,"glass",6)){
    if(argc>1){ui_glass=(argv[1][0]=='o'&&argv[1][1]=='n');ui_invalidate();}
    term_printf("liquid glass: %s",ui_glass?"on":"off");
  }
  else if(!memcmp(c,"hue",4)){
    if(argc>1){int v=0;for(char*q=argv[1];*q>='0'&&*q<='9';q++)v=v*10+(*q-'0');
      ui_hue=v%360;ui_regen_wall();}
    term_printf("wallpaper hue: %d",ui_hue);
  }
  else if(!memcmp(c,"win",4)){
    for(int i=0;i<MAXW;i++)if(wins[i].used&&wins[i].app)
      term_printf("#%d %s (%d,%d %dx%d)%s",i,wins[i].title,wins[i].x,wins[i].y,
                  wins[i].w,wins[i].h,wins[i].hidden?" [minimized]":"");
  }
  else if(!memcmp(c,"about",6))term_scroll("ZoneOS 0.1 Aurora - ZoneKernel, single-core, event-driven");
  else if(!memcmp(c,"reboot",7))reboot();
  else term_printf("zone: command not found: %s",c);
}

/* ===== Calculator ===== */
static int calc_id=-1;
static struct { double acc,cur,step; int op,fresh,dec,flash; u32 flash_until; char disp[24]; } C;
static const char*calc_btns[20]={"C","+/-","%","/","7","8","9","*","4","5","6","-","1","2","3","+","0",".","="," "};
static void ftoa(double v,char*out){
  if(v<0){*out++='-';v=-v;}
  if(v>999999999.0){memcpy(out,"overflow",9);return;}
  u32 ip=(u32)v;
  u32 fp=(u32)((v-ip)*1000000+0.5);
  if(fp>=1000000){ip++;fp-=1000000;}
  char t[12];int n=0;do{t[n++]='0'+ip%10;ip/=10;}while(ip);
  while(n)*out++=t[--n];
  if(fp){*out++='.';
    char f[7];for(int i=5;i>=0;i--){f[i]='0'+fp%10;fp/=10;}
    int last=5;while(last>0&&f[last]=='0')last--;
    for(int i=0;i<=last;i++)*out++=f[i];}
  *out=0;
}
static void calc_apply(void){
  switch(C.op){case '+':C.acc+=C.cur;break;case '-':C.acc-=C.cur;break;
    case '*':C.acc*=C.cur;break;case '/':C.acc=C.cur!=0?C.acc/C.cur:0;break;}
  C.cur=C.acc;C.op=0;C.fresh=1;C.dec=0;
}
static void calc_draw(win_t*w){
  gfx_fill(&w->s,MARGIN,MARGIN+TITLE_H,w->w,w->h-TITLE_H,RGB(38,38,44));
  ftoa(C.cur,C.disp);
  int tw=gfx_tw(C.disp,2);
  gfx_text(&w->s,MARGIN+w->w-14-tw,MARGIN+TITLE_H+14,C.disp,ARGB(255,255,255,255),2);
  int bw=(w->w-24-3*6)/4,bh=40;
  for(int i=0;i<19;i++){
    int col=i%4,row=i/4;
    int bx=MARGIN+12+col*(bw+6),by=MARGIN+TITLE_H+52+row*(bh+6);
    u32 c=RGB(88,88,96);
    if(i%4==3)c=RGB(255,159,10);
    if(i<3)c=RGB(64,64,72);
    if(C.flash==i&&ticks<C.flash_until)c=RGB(140,140,150);
    gfx_round(&w->s,bx,by,bw,bh,8,ARGB(255,(c>>16)&255,(c>>8)&255,c&255));
    gfx_text(&w->s,bx+bw/2-gfx_tw(calc_btns[i],1)/2,by+bh/2-4,calc_btns[i],ARGB(255,255,255,255),1);
  }
  win_damage(w);
}
static void calc_press(win_t*w,int i){
  const char*b=calc_btns[i];
  C.flash=i;C.flash_until=ticks+120;
  if(b[0]>='0'&&b[0]<='9'&&b[1]==0){
    if(C.fresh){C.cur=0;C.fresh=0;}
    if(C.dec){C.cur+=(b[0]-'0')*C.step;C.step*=0.1;}
    else C.cur=C.cur*10+(b[0]-'0');
  }
  else if(b[0]=='.'){
    if(C.fresh){C.cur=0;C.fresh=0;}
    if(!C.dec){C.dec=1;C.step=0.1;}
  }
  else if(b[0]=='C'&&b[1]==0){C.acc=0;C.cur=0;C.op=0;C.fresh=1;C.dec=0;}
  else if(b[0]=='+'&&b[1]=='/'){C.cur=-C.cur;}
  else if(b[0]=='%'){C.cur/=100;}
  else if(b[0]=='='){if(C.op)calc_apply();}
  else{if(C.op&&!C.fresh)calc_apply();else C.acc=C.cur;C.op=b[0];C.fresh=1;C.dec=0;}
  calc_draw(w);
}
static void calc_click(win_t*w,int x,int y){
  int bw=(w->w-24-3*6)/4,bh=40;
  for(int i=0;i<19;i++){
    int col=i%4,row=i/4;
    int bx=12+col*(bw+6),by=TITLE_H+52+row*(bh+6);
    if(x>=bx&&x<bx+bw&&y>=by&&y<by+bh){calc_press(w,i);return;}
  }
}
static void calc_key(win_t*w,u16 k){
  if(k>='0'&&k<='9'){char b[2]={(char)k,0};
    for(int i=0;i<19;i++)if(calc_btns[i][0]==b[0]&&calc_btns[i][1]==0){calc_press(w,i);return;}}
  const char*map="+-*/";
  for(int m=0;m<4;m++)if(k==(u8)map[m])
    for(int i=0;i<19;i++)if(calc_btns[i][0]==map[m]&&calc_btns[i][1]==0){calc_press(w,i);return;}
  if(k=='\n'||k=='=')calc_press(w,18);
  if(k=='c')calc_press(w,0);
}
static void calc_frame(win_t*w,u32 now){
  if(C.flash>=0&&C.flash_until<=now){C.flash=-1;calc_draw(w);}
}

/* ===== Notes ===== */
static int notes_id=-1;
static struct { char buf[4096]; int len,caret; } N;
static void notes_draw(win_t*w){
  gfx_fill(&w->s,MARGIN,MARGIN+TITLE_H,w->w,w->h-TITLE_H,RGB(255,252,240));
  gfx_fill(&w->s,MARGIN,MARGIN+TITLE_H,w->w,6,RGB(255,214,10));
  int cx=MARGIN+12,cy=MARGIN+TITLE_H+16,maxw=w->w-24;
  int x=cx,y=cy,px_=cx,py_=cy;
  for(int i=0;i<=N.len;i++){
    if(i==N.caret){px_=x;py_=y;}
    char ch=(i<N.len)?N.buf[i]:'\n';
    if(ch=='\n'||x-cx>maxw-8){x=cx;y+=16;continue;}
    char t[2]={ch,0};
    gfx_text(&w->s,x,y,t,ARGB(255,50,45,35),1);
    x+=8;
  }
  if(blink_on&&focus_id==w->id)
    gfx_fill(&w->s,px_,py_,2,10,RGB(200,120,0));
  win_damage(w);
}
static void notes_key(win_t*w,u16 k){
  if(k==8){if(N.caret>0){for(int i=N.caret-1;i<N.len-1;i++)N.buf[i]=N.buf[i+1];N.len--;N.caret--;}}
  else if(k==KEY_LEFT){if(N.caret>0)N.caret--;}
  else if(k==KEY_RIGHT){if(N.caret<N.len)N.caret++;}
  else if((k>=32&&k<127)||k=='\n'){
    if(N.len<4090){
      for(int i=N.len;i>N.caret;i--)N.buf[i]=N.buf[i-1];
      N.buf[N.caret++]=(k=='\n')?'\n':(char)k;N.len++;
    }
  }
  notes_draw(w);
}

/* ===== Settings ===== */
static int set_id=-1;
static struct { int knob[3]; int knob_t[3]; int drag_hue; u32 hue_last; } S;
static void settings_draw(win_t*w){
  gfx_fill(&w->s,MARGIN,MARGIN+TITLE_H,w->w,w->h-TITLE_H,RGB(246,246,248));
  const char*labels[3]={"Liquid Glass","Reduce Motion","Show FPS"};
  for(int i=0;i<3;i++){
    int y=MARGIN+TITLE_H+18+i*46;
    gfx_text(&w->s,MARGIN+16,y+4,labels[i],ARGB(255,40,40,45),1);
    int kx=MARGIN+w->w-64;
    int k=S.knob[i];
    u32 track=k>127?RGB(52,199,89):RGB(210,210,215);
    gfx_round(&w->s,kx,y,44,22,11,ARGB(255,(track>>16)&255,(track>>8)&255,track&255));
    gfx_circle(&w->s,kx+11+(k*22)/255,y+11,9,ARGB(255,255,255,255));
  }
  int y=MARGIN+TITLE_H+18+3*46;
  gfx_text(&w->s,MARGIN+16,y+4,"Wallpaper Hue",ARGB(255,40,40,45),1);
  int sx=MARGIN+16,sw=w->w-32;
  for(int i=0;i<sw;i++){
    int hh=i*360/sw;
    int r=(hh<120)?255-hh*255/120:(hh>240?(hh-240)*255/120:0);
    int g=(hh<120)?hh*255/120:(hh<240?255-(hh-120)*255/120:0);
    int b=(hh>120&&hh<240)?(hh-120)*255/120:(hh>=240?255-(hh-240)*255/120:0);
    gfx_fill(&w->s,sx+i,y+26,1,8,RGB(r,g,b));
  }
  int kx=sx+ui_hue*sw/360;
  gfx_circle(&w->s,kx,y+30,8,ARGB(255,255,255,255));
  gfx_circle(&w->s,kx,y+30,6,ARGB(255,90,90,95));
  win_damage(w);
}
static void settings_toggle(int i){
  int*v=i==0?&ui_glass:i==1?&ui_reduce:&ui_fps;
  *v=!*v;
  S.knob_t[i]=*v?255:0;
  if(i<2)ui_invalidate();else{win_t*w=W(set_id);if(w)settings_draw(w);}
}
static void settings_click(win_t*w,int x,int y){
  for(int i=0;i<3;i++){
    int ry=TITLE_H+18+i*46;
    if(y>=ry&&y<ry+22&&x>=w->w-64&&x<w->w-20){settings_toggle(i);return;}
  }
  int ry=TITLE_H+18+3*46;
  if(y>=ry+18&&y<ry+44){S.drag_hue=1;capture_id=w->id;}
}
static void settings_frame(win_t*w,u32 now){
  int changed=0;
  for(int i=0;i<3;i++){
    int target=S.knob_t[i];
    if(S.knob[i]!=target){
      int d=target-S.knob[i];
      S.knob[i]+=d/3+(d>0?1:-1);
      if((d>0&&S.knob[i]>target)||(d<0&&S.knob[i]<target))S.knob[i]=target;
      changed=1;
    }
  }
  if(changed)settings_draw(w);
  (void)now;
}
static void settings_drag(win_t*w,int x){
  if(!S.drag_hue)return;
  int sx=16,sw=w->w-32;
  int h=(x-sx)*360/sw;if(h<0)h=0;if(h>359)h=359;
  ui_hue=h;
  if(ticks-S.hue_last>80){S.hue_last=ticks;ui_regen_wall();}
  settings_draw(w);
}

/* ===== About ===== */
static int about_id=-1; static u32 about_last;
static void about_draw(win_t*w){
  gfx_fill(&w->s,MARGIN,MARGIN+TITLE_H,w->w,w->h-TITLE_H,RGB(246,246,248));
  int cx=MARGIN+w->w/2;
  gfx_round(&w->s,cx-28,MARGIN+TITLE_H+16,56,56,14,ARGB(255,10,132,255));
  gfx_text(&w->s,cx-16,MARGIN+TITLE_H+28,"Z",ARGB(255,255,255,255),4);
  const char*t="ZoneOS";
  gfx_text(&w->s,cx-gfx_tw(t,2)/2,MARGIN+TITLE_H+84,t,ARGB(255,30,30,35),2);
  const char*v="Version 0.1 Aurora";
  gfx_text(&w->s,cx-gfx_tw(v,1)/2,MARGIN+TITLE_H+108,v,ARGB(255,120,120,128),1);
  gfx_text(&w->s,MARGIN+16,MARGIN+TITLE_H+132,g_brand,ARGB(255,70,70,75),1);
  char tmp[96];int o=0;
  const char*p="RAM: ";while(*p)tmp[o++]=*p++;
  u32 vv=pmm_total_kb()/1024;char t2[12];int k=0;
  do{t2[k++]='0'+vv%10;vv/=10;}while(vv);
  while(k)tmp[o++]=t2[--k];
  p=" MiB   Display: ";while(*p)tmp[o++]=*p++;
  vv=scr_w;k=0;do{t2[k++]='0'+vv%10;vv/=10;}while(vv);
  while(k)tmp[o++]=t2[--k];
  tmp[o++]='x';
  vv=scr_h;k=0;do{t2[k++]='0'+vv%10;vv/=10;}while(vv);
  while(k)tmp[o++]=t2[--k];
  tmp[o]=0;
  gfx_text(&w->s,MARGIN+16,MARGIN+TITLE_H+152,tmp,ARGB(255,70,70,75),1);
  u32 s=ticks/1000;
  o=0;p="Uptime: ";while(*p)tmp[o++]=*p++;
  vv=s/60;k=0;do{t2[k++]='0'+vv%10;vv/=10;}while(vv);
  while(k)tmp[o++]=t2[--k];
  tmp[o++]='m';tmp[o++]=' ';
  vv=s%60;k=0;do{t2[k++]='0'+vv%10;vv/=10;}while(vv);
  while(k)tmp[o++]=t2[--k];
  tmp[o++]='s';tmp[o]=0;
  gfx_text(&w->s,MARGIN+16,MARGIN+TITLE_H+172,tmp,ARGB(255,70,70,75),1);
  const char*bd="Built "__DATE__;
  gfx_text(&w->s,cx-gfx_tw(bd,1)/2,MARGIN+TITLE_H+192,bd,ARGB(255,150,150,158),1);
  const char*kk="ZoneKernel - damage-composited, event-driven";
  gfx_text(&w->s,cx-gfx_tw(kk,1)/2,MARGIN+TITLE_H+206,kk,ARGB(255,150,150,158),1);
  win_damage(w);
}
static void about_frame(win_t*w,u32 now){
  if(now-about_last>=1000){about_last=now;about_draw(w);}
}

/* ---------------- launch / dock / menu ---------------- */
static const char*app_names[5]={"Terminal","Calculator","Notes","Settings","About"};
static int app_ids[5]={-1,-1,-1,-1,-1};
static void launch(int app){
  if(app_ids[app]>=0&&W(app_ids[app])){
    win_t*w=W(app_ids[app]);
    if(w->hidden){
      w->hidden=0;
      anim_start(w,w->x,w->y+40,0,w->x,w->y,255,180,1);
    }
    win_raise(w->id);return;
  }
  static const int dims[5][2]={{760,500},{260,400},{520,420},{420,340},{460,320}};
  int n=0;for(int i=0;i<MAXW;i++)if(wins[i].used&&wins[i].app)n++;
  int x=120+n*28,y=80+n*22;
  if(x+dims[app][0]>(int)scr_w-40)x=scr_w-40-dims[app][0];
  if(y+dims[app][1]>(int)scr_h-DOCK_H-30)y=60;
  int id=win_create(app+1,app_names[app],x,y,dims[app][0],dims[app][1],WF_APP);
  if(id<0)return;
  win_t*w=W(id);
  app_ids[app]=id;
  switch(app){
    case 0:term_id=id;w->key=term_key;w->can_max=1;
      if(T.nlines==0)term_scroll("ZoneOS Terminal - type 'help' for commands");
      term_draw(w);break;
    case 1:calc_id=id;w->click=calc_click;w->key=calc_key;w->frame=calc_frame;
      C.flash=-1;calc_draw(w);break;
    case 2:notes_id=id;w->key=notes_key;w->can_max=1;notes_draw(w);break;
    case 3:set_id=id;w->click=settings_click;w->frame=settings_frame;
      S.knob[0]=ui_glass?255:0;S.knob[1]=ui_reduce?255:0;S.knob[2]=ui_fps?255:0;
      S.knob_t[0]=S.knob[0];S.knob_t[1]=S.knob[1];S.knob_t[2]=S.knob[2];
      settings_draw(w);break;
    case 4:about_id=id;w->frame=about_frame;about_draw(w);break;
  }
  focus_id=id;paint_title(w);
  anim_start(w,x,y+24,0,x,y,255,180,1);
  win_raise(id);
}
static void app_closed(int app){
  for(int i=0;i<5;i++)if(app_ids[i]>=0&&!W(app_ids[i]))app_ids[i]=-1;
  if(term_id>=0&&!W(term_id))term_id=-1;
  if(calc_id>=0&&!W(calc_id))calc_id=-1;
  if(notes_id>=0&&!W(notes_id))notes_id=-1;
  if(set_id>=0&&!W(set_id))set_id=-1;
  if(about_id>=0&&!W(about_id))about_id=-1;
  (void)app;
}
static void close_win(win_t*w){
  anim_start(w,w->x,w->y,w->alpha,w->x,w->y-12,0,120,2);
}
static void minimize_win(win_t*w){
  anim_start(w,w->x,w->y,w->alpha,w->x,(int)scr_h-DOCK_H,0,200,3);
}
static void maximize_win(win_t*w){
  if(!w->can_max)return;
  win_damage(w);
  if(!w->maximized){
    w->rx=w->x;w->ry=w->y;w->rw=w->w;w->rh=w->h;
    w->x=8;w->y=MENU_H+6;w->w=scr_w-16;w->h=scr_h-MENU_H-DOCK_H-20;
    w->maximized=1;
  }else{
    w->x=w->rx;w->y=w->ry;w->w=w->rw;w->h=w->rh;w->maximized=0;
  }
  kfree(w->s.px);surf_alloc(&w->s,w->w+2*MARGIN,w->h+2*MARGIN);
  win_paint_base(w);
  if(w->id==term_id)term_draw(w);
  else if(w->id==notes_id)notes_draw(w);
  win_damage(w);
}

static int dock_id=-1,menu_id=-1,pop_id=-1;
static int dock_sizes[5],dock_targets[5];
static void dock_draw(win_t*w){
  memset(w->s.px,0,w->s.w*w->s.h*4);
  int oy=28;
  static const u32 ic[5][2]={{RGB(45,45,58),RGB(26,26,36)},{RGB(255,159,10),RGB(255,122,0)},
    {RGB(255,214,10),RGB(255,179,0)},{RGB(142,142,147),RGB(90,90,94)},{RGB(10,132,255),RGB(0,96,223)}};
  for(int i=0;i<5;i++){
    int s=dock_sizes[i];if(s<8)s=8;
    int cx=MARGIN+16+i*62+24-s/2;
    int cy=oy+MARGIN+DOCK_H-10-s;
    for(int y=0;y<s;y++){
      int f=y*255/s;
      u32 c1=ic[i][0],c2=ic[i][1];
      int r=(((c1>>16)&255)*(255-f)+((c2>>16)&255)*f)>>8;
      int g=(((c1>>8)&255)*(255-f)+((c2>>8)&255)*f)>>8;
      int b=((c1&255)*(255-f)+(c2&255)*f)>>8;
      gfx_round(&w->s,cx,cy+y,s,1,s/5>0?s/5:1,ARGB(255,r,g,b));
    }
    const char*gl[5]={">_","=","N","S","i"};
    gfx_text(&w->s,cx+s/2-gfx_tw(gl[i],1)/2,cy+s/2-4,gl[i],ARGB(255,255,255,255),1);
    if(app_ids[i]>=0&&W(app_ids[i]))
      gfx_circle(&w->s,MARGIN+16+i*62+24,oy+MARGIN+DOCK_H-4,2,ARGB(220,40,40,45));
    if(hover_dock==i){
      int tw=gfx_tw(app_names[i],1)+12;
      int tx=MARGIN+16+i*62+24-tw/2;
      gfx_round(&w->s,tx,oy-2,tw,16,5,ARGB(200,30,30,36));
      gfx_text(&w->s,tx+6,oy+2,app_names[i],ARGB(255,240,240,245),1);
    }
  }
  win_damage(w);
}
static int dock_hit(int x,int y){
  win_t*w=W(dock_id);if(!w)return -1;
  if(y<w->y+28||y>w->y+28+DOCK_H)return -1;
  for(int i=0;i<5;i++){
    int cx=w->x+16+i*62;
    if(x>=cx&&x<cx+48)return i;
  }
  return -1;
}

static char clock_str[24]; static u32 clock_last;
static const char*menu_items[2]={"ZoneOS","Apps"};
static int menu_x[2],menu_w[2];
static void menu_draw(win_t*w){
  memset(w->s.px,0,w->s.w*w->s.h*4);
  gfx_round(&w->s,MARGIN+8,MARGIN+5,18,18,5,ARGB(255,30,30,36));
  gfx_text(&w->s,MARGIN+13,MARGIN+10,"Z",ARGB(255,255,255,255),1);
  int x=34;
  for(int i=0;i<2;i++){
    menu_x[i]=x;menu_w[i]=gfx_tw(menu_items[i],1)+14;
    if(hover_menu==i)
      gfx_round(&w->s,MARGIN+x-4,MARGIN+4,menu_w[i]+2,20,5,ARGB(60,0,0,0));
    gfx_text(&w->s,MARGIN+x+3,MARGIN+10,menu_items[i],ARGB(255,25,25,30),1);
    x+=menu_w[i]+12;
  }
  if(ui_fps){
    char f[16];int o=0;u32 v=fps_val;char t[12];int k=0;
    do{t[k++]='0'+v%10;v/=10;}while(v);
    while(k)f[o++]=t[--k];
    const char*q=" fps";while(*q)f[o++]=*q++;f[o]=0;
    gfx_text(&w->s,MARGIN+(int)scr_w-260,MARGIN+10,f,ARGB(255,60,60,66),1);
  }
  gfx_text(&w->s,MARGIN+(int)scr_w-gfx_tw(clock_str,1)-12,MARGIN+10,clock_str,ARGB(255,25,25,30),1);
  win_damage(w);
}
static void clock_update(void){
  rtc_t t;rtc_read(&t);
  static const char*wd[7]={"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
  int y=t.year,m=t.mon,d=t.day;
  static const int tt[12]={0,3,2,5,0,3,5,1,4,6,2,4};
  if(m<3)y--;
  int dow=(y+y/4-y/100+y/400+tt[m-1]+d)%7;
  char b[24];int o=0;
  const char*p=wd[dow];while(*p)b[o++]=*p++;
  b[o++]=' ';
  b[o++]='0'+t.hour/10;b[o++]='0'+t.hour%10;b[o++]=':';
  b[o++]='0'+t.min/10;b[o++]='0'+t.min%10;b[o]=0;
  if(memcmp(b,clock_str,24)){
    memcpy(clock_str,b,24);
    win_t*w=W(menu_id);if(w)menu_draw(w);
  }
}

typedef struct { const char*label; int action; } popitem_t;
static popitem_t pop_items[8]; static int pop_n,pop_owner;
static void pop_close(void){
  if(pop_id>=0){win_t*w=W(pop_id);if(w)win_damage(w);win_remove(pop_id);pop_id=-1;}
}
static void pop_draw(win_t*w){
  memset(w->s.px,0,w->s.w*w->s.h*4);
  for(int i=0;i<pop_n;i++){
    int y=MARGIN+6+i*26;
    if(hover_pop==i)gfx_round(&w->s,MARGIN+5,y-3,w->w-10,24,6,ARGB(70,10,132,255));
    gfx_text(&w->s,MARGIN+14,y+3,pop_items[i].label,ARGB(255,20,20,25),1);
  }
  win_damage(w);
}
static void pop_open(int owner){
  pop_close();
  pop_n=0;pop_owner=owner;
  if(owner==0){
    pop_items[pop_n].label="About ZoneOS";pop_items[pop_n].action=10;pop_n++;
    pop_items[pop_n].label="Settings...";pop_items[pop_n].action=11;pop_n++;
    pop_items[pop_n].label="Reboot";pop_items[pop_n].action=12;pop_n++;
  }else{
    for(int i=0;i<5;i++){pop_items[pop_n].label=app_names[i];pop_items[pop_n].action=i;pop_n++;}
  }
  int w=200,h=pop_n*26+12;
  int x=menu_x[owner]-4;
  pop_id=win_create(APP_NONE,"",x,MENU_H,w,h,WF_POP|WF_GLASSFULL|WF_NOTITLE);
  win_t*pw=W(pop_id);
  if(pw){pw->gr=10;pw->gc=15;pop_draw(pw);anim_start(pw,x,MENU_H,0,x,MENU_H,255,120,1);}
}
static void pop_action(int a){
  pop_close();
  if(a==10)launch(4);
  else if(a==11)launch(3);
  else if(a==12)reboot();
  else if(a>=0&&a<5)launch(a);
}

/* ---------------- input ---------------- */
void ui_key(u16 k){
  if(pop_id>=0){
    if(k==27){pop_close();return;}
    if(k==KEY_DOWN){hover_pop=(hover_pop+1)%pop_n;pop_draw(W(pop_id));return;}
    if(k==KEY_UP){hover_pop=(hover_pop+pop_n-1)%pop_n;pop_draw(W(pop_id));return;}
    if(k=='\n'&&hover_pop>=0){pop_action(pop_items[hover_pop].action);return;}
    return;
  }
  win_t*w=W(focus_id);
  if(w&&w->key)w->key(w,k);
}
void ui_mouse(mouse_ev_t*ev){
  mx+=ev->dx;my+=ev->dy;
  if(mx<0)mx=0;if(my<0)my=0;
  if(mx>(int)scr_w-1)mx=scr_w-1;if(my>(int)scr_h-1)my=scr_h-1;
  int prev=mbtn;mbtn=ev->btn;
  cursor_move();

  if(drag_id>=0&&(mbtn&1)){
    win_t*w=W(drag_id);
    if(w){
      w->x=mx-drag_ox;w->y=my-drag_oy;
      if(w->y<MENU_H)w->y=MENU_H;
      if(w->x<-(w->w-80))w->x=-(w->w-80);
      if(w->x>(int)scr_w-80)w->x=scr_w-80;
    }
    return;
  }
  if(capture_id>=0&&(mbtn&1)){
    win_t*w=W(capture_id);
    if(w&&w->id==set_id)settings_drag(w,mx-w->x);
    return;
  }

  int dh=dock_hit(mx,my);
  if(dh!=hover_dock){
    hover_dock=dh;
    for(int i=0;i<5;i++)dock_targets[i]=(i==dh)?58:48;
    win_t*w=W(dock_id);if(w)dock_draw(w);
  }
  int mh=-1;
  if(my<MENU_H)for(int i=0;i<2;i++)
    if(mx>=menu_x[i]-4&&mx<menu_x[i]+menu_w[i])mh=i;
  if(mh!=hover_menu){hover_menu=mh;win_t*w=W(menu_id);if(w)menu_draw(w);}
  if(pop_id>=0){
    win_t*w=W(pop_id);
    int hp=-1;
    if(w&&mx>=w->x&&mx<w->x+w->w&&my>=w->y&&my<w->y+w->h)
      hp=(my-w->y-6)/26;
    if(hp<0||hp>=pop_n)hp=-1;
    if(hp!=hover_pop){hover_pop=hp;pop_draw(w);}
  }
  win_t*f=W(focus_id);
  int ht=-1;
  if(f&&mx>=f->x&&mx<f->x+70&&my>=f->y+4&&my<f->y+24)
    ht=(mx-f->x-10)/20;
  if(ht<0||ht>2)ht=-1;
  if(ht!=hover_traffic){hover_traffic=ht;if(f){paint_title(f);win_damage(f);}}

  if((mbtn&1)&&!(prev&1)){
    if(pop_id>=0){
      win_t*w=W(pop_id);
      if(w&&mx>=w->x&&mx<w->x+w->w&&my>=w->y&&my<w->y+w->h){
        int row=(my-w->y-6)/26;
        if(row>=0&&row<pop_n){pop_action(pop_items[row].action);return;}
      }
      if(mh<0){pop_close();}
    }
    if(my<MENU_H){
      if(mh>=0){if(pop_id>=0&&pop_owner==mh)pop_close();else pop_open(mh);}
      else pop_close();
      return;
    }
    if(dh>=0){pop_close();launch(dh);return;}
    pop_close();
    for(int i=zn-1;i>=0;i--){
      win_t*w=W(z[i]);
      if(!w||w->hidden||is_special(w))continue;
      if(mx>=w->x&&mx<w->x+w->w&&my>=w->y&&my<w->y+w->h){
        if(focus_id!=w->id)win_raise(w->id);
        if(my<w->y+TITLE_H){
          if(mx<w->x+70){
            int b=(mx-w->x-10)/20;
            if(b==0)close_win(w);
            else if(b==1)minimize_win(w);
            else if(b==2)maximize_win(w);
          }else{
            drag_id=w->id;drag_ox=mx-w->x;drag_oy=my-w->y;
          }
        }else if(w->click){
          w->click(w,mx-w->x,my-w->y);
        }
        return;
      }
    }
  }
  if(!(mbtn&1)&&(prev&1)){
    drag_id=-1;
    if(capture_id>=0){
      win_t*w=W(capture_id);
      if(w&&w->id==set_id&&S.drag_hue){S.drag_hue=0;ui_regen_wall();}
    }
    capture_id=-1;
  }
}

/* ---------------- frame ---------------- */
void ui_frame(u32 now){
  for(int i=0;i<MAXW;i++){
    win_t*w=&wins[i];
    if(!w->used||!w->anim)continue;
    u32 p=(now-w->at0)*1000/w->adur;
    int done=p>=1000;if(done)p=1000;
    int e=ease(p);
    win_damage(w);
    w->x=w->fx+(w->tx-w->fx)*e/1000;
    w->y=w->fy+(w->ty-w->fy)*e/1000;
    w->alpha=w->fa+(w->ta-w->fa)*e/1000;
    win_damage(w);
    if(done){
      int kind=w->anim;w->anim=0;
      if(kind==2){int app=w->app-1;win_remove(w->id);app_closed(app);
        win_t*d=W(dock_id);if(d)dock_draw(d);}
      else if(kind==3){w->hidden=1;w->x=w->tx;w->y=w->ty;}
    }
  }
  int dock_changed=0;
  for(int i=0;i<5;i++){
    if(dock_sizes[i]!=dock_targets[i]){
      int d=dock_targets[i]-dock_sizes[i];
      dock_sizes[i]+=d/3+(d>0?1:-1);
      if((d>0&&dock_sizes[i]>dock_targets[i])||(d<0&&dock_sizes[i]<dock_targets[i]))
        dock_sizes[i]=dock_targets[i];
      dock_changed=1;
    }
  }
  if(dock_changed){win_t*w=W(dock_id);if(w)dock_draw(w);}
  if(now-blink_last>=500){
    blink_last=now;blink_on=!blink_on;
    win_t*w=W(focus_id);
    if(w&&w->id==term_id)term_draw(w);
    else if(w&&w->id==notes_id)notes_draw(w);
  }
  if(now-clock_last>=1000){clock_last=now;clock_update();}
  if(boot_fade<255){
    u32 d=ui_reduce?1:300;
    u32 bf=(now-boot_fade_start)*255/d;
    boot_fade=bf>255?255:(int)bf;
    ui_invalidate();
  }
  for(int i=0;i<MAXW;i++){
    win_t*w=&wins[i];
    if(w->used&&!w->hidden&&w->frame)w->frame(w,now);
  }
  for(int i=0;i<MAXW;i++){
    win_t*w=&wins[i];
    if(!w->used)continue;
    if(w->x!=w->lx||w->y!=w->ly){
      damage(w->lx-MARGIN,w->ly-MARGIN,w->w+2*MARGIN,w->h+2*MARGIN);
      damage(w->x-MARGIN,w->y-MARGIN,w->w+2*MARGIN,w->h+2*MARGIN);
    }
  }
  if(!damage_n)return;
  if(now-last_present<8)return;
  merge_damage();
  for(int i=0;i<damage_n;i++)
    compose_rect(dmg[i].x,dmg[i].y,dmg[i].w,dmg[i].h);
  for(int i=0;i<MAXW;i++){win_t*w=&wins[i];if(w->used){w->lx=w->x;w->ly=w->y;}}
  int cursor_dirty=0;
  for(int i=0;i<damage_n;i++){
    present_rect(dmg[i].x,dmg[i].y,dmg[i].w,dmg[i].h);
    if(cur_saved&&mx<dmg[i].x+dmg[i].w&&mx+CUR_W>dmg[i].x&&
       my<dmg[i].y+dmg[i].h&&my+CUR_H>dmg[i].y)cursor_dirty=1;
  }
  damage_n=0;frames++;last_present=now;
  if(cursor_dirty)cursor_refresh();
  if(now-fps_last>=1000){
    fps_val=frames;frames=0;fps_last=now;
    if(ui_fps){win_t*w=W(menu_id);if(w)menu_draw(w);}
  }
}

void ui_regen_wall(void){gfx_wallpaper(&wall,ui_hue);ui_invalidate();}

void ui_init(void){
  surf_alloc(&back,scr_w,scr_h);
  surf_alloc(&wall,scr_w,scr_h);
  gfx_wallpaper(&wall,ui_hue);
  mx=scr_w/2;my=scr_h/2;
  menu_id=win_create(APP_NONE,"",(int)0,0,scr_w,MENU_H,WF_MENU|WF_GLASSFULL|WF_NOTITLE);
  int dock_w=5*62+18;
  dock_id=win_create(APP_NONE,"",(scr_w-dock_w)/2,scr_h-DOCK_H-10-28,dock_w,DOCK_H+28,
                     WF_DOCK|WF_GLASSFULL|WF_NOTITLE);
  win_t*d=W(dock_id);
  if(d){d->gy=28;d->gh=DOCK_H;d->gr=12;d->gc=15;}
  for(int i=0;i<5;i++){dock_sizes[i]=48;dock_targets[i]=48;}
  clock_update();
  win_t*m=W(menu_id);if(m)menu_draw(m);
  if(d)dock_draw(d);
  boot_fade=255;boot_fade_start=ticks;
  launch(0);
  ui_invalidate();
  kprintf("[ui] compositor up: %ux%u, damage-driven, glass=%d\n",scr_w,scr_h,ui_glass);
}
