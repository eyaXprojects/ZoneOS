#include "kernel.h"

const u8 font8[96][8]={
{0,0,0,0,0,0,0,0},{0x18,0x3C,0x3C,0x18,0x18,0,0x18,0},{0x36,0x36,0,0,0,0,0,0},
{0x36,0x36,0x7F,0x36,0x7F,0x36,0x36,0},{0x0C,0x3E,0x03,0x1E,0x30,0x1F,0x0C,0},
{0,0x63,0x33,0x18,0x0C,0x66,0x63,0},{0x1C,0x36,0x1C,0x6E,0x3B,0x33,0x6E,0},
{0x06,0x06,0x03,0,0,0,0,0},{0x18,0x0C,0x06,0x06,0x06,0x0C,0x18,0},
{0x06,0x0C,0x18,0x18,0x18,0x0C,0x06,0},{0,0x66,0x3C,0xFF,0x3C,0x66,0,0},
{0,0x0C,0x0C,0x3F,0x0C,0x0C,0,0},{0,0,0,0,0,0x0C,0x0C,0x06},
{0,0,0,0x3F,0,0,0,0},{0,0,0,0,0,0x0C,0x0C,0},
{0x60,0x30,0x18,0x0C,0x06,0x03,0x01,0},{0x3E,0x63,0x73,0x7B,0x6F,0x67,0x3E,0},
{0x0C,0x0E,0x0C,0x0C,0x0C,0x0C,0x3F,0},{0x1E,0x33,0x30,0x1C,0x06,0x33,0x3F,0},
{0x1E,0x33,0x30,0x1C,0x30,0x33,0x1E,0},{0x38,0x3C,0x36,0x33,0x7F,0x30,0x78,0},
{0x3F,0x03,0x1F,0x30,0x30,0x33,0x1E,0},{0x1C,0x06,0x03,0x1F,0x33,0x33,0x1E,0},
{0x3F,0x33,0x30,0x18,0x0C,0x0C,0x0C,0},{0x1E,0x33,0x33,0x1E,0x33,0x33,0x1E,0},
{0x1E,0x33,0x33,0x3E,0x30,0x18,0x0E,0},{0,0x0C,0x0C,0,0,0x0C,0x0C,0},
{0,0x0C,0x0C,0,0,0x0C,0x0C,0x06},{0x18,0x0C,0x06,0x03,0x06,0x0C,0x18,0},
{0,0,0x3F,0,0,0x3F,0,0},{0x06,0x0C,0x18,0x30,0x18,0x0C,0x06,0},
{0x1E,0x33,0x30,0x18,0x0C,0,0x0C,0},{0x3E,0x63,0x7B,0x7B,0x7B,0x03,0x1E,0},
{0x0C,0x1E,0x33,0x33,0x3F,0x33,0x33,0},{0x3F,0x66,0x66,0x3E,0x66,0x66,0x3F,0},
{0x3C,0x66,0x03,0x03,0x03,0x66,0x3C,0},{0x1F,0x36,0x66,0x66,0x66,0x36,0x1F,0},
{0x7F,0x46,0x16,0x1E,0x16,0x46,0x7F,0},{0x7F,0x46,0x16,0x1E,0x16,0x06,0x0F,0},
{0x3C,0x66,0x03,0x03,0x73,0x66,0x7C,0},{0x33,0x33,0x33,0x3F,0x33,0x33,0x33,0},
{0x1E,0x0C,0x0C,0x0C,0x0C,0x0C,0x1E,0},{0x78,0x30,0x30,0x30,0x33,0x33,0x1E,0},
{0x67,0x66,0x36,0x1E,0x36,0x66,0x67,0},{0x0F,0x06,0x06,0x06,0x46,0x66,0x7F,0},
{0x63,0x77,0x7F,0x7F,0x6B,0x63,0x63,0},{0x63,0x67,0x6F,0x7B,0x73,0x63,0x63,0},
{0x1C,0x36,0x63,0x63,0x63,0x36,0x1C,0},{0x3F,0x66,0x66,0x3E,0x06,0x06,0x0F,0},
{0x1E,0x33,0x33,0x33,0x3B,0x1E,0x38,0},{0x3F,0x66,0x66,0x3E,0x36,0x66,0x67,0},
{0x1E,0x33,0x07,0x0E,0x38,0x33,0x1E,0},{0x3F,0x2D,0x0C,0x0C,0x0C,0x0C,0x1E,0},
{0x33,0x33,0x33,0x33,0x33,0x33,0x3F,0},{0x33,0x33,0x33,0x33,0x33,0x1E,0x0C,0},
{0x63,0x63,0x63,0x6B,0x7F,0x77,0x63,0},{0x63,0x63,0x36,0x1C,0x1C,0x36,0x63,0},
{0x33,0x33,0x33,0x1E,0x0C,0x0C,0x1E,0},{0x7F,0x63,0x31,0x18,0x4C,0x66,0x7F,0},
{0x1E,0x06,0x06,0x06,0x06,0x06,0x1E,0},{0x03,0x06,0x0C,0x18,0x30,0x60,0x40,0},
{0x1E,0x18,0x18,0x18,0x18,0x18,0x1E,0},{0x08,0x1C,0x36,0x63,0,0,0,0},
{0,0,0,0,0,0,0,0xFF},{0x0C,0x0C,0x18,0,0,0,0,0},
{0,0,0x1E,0x30,0x3E,0x33,0x6E,0},{0x07,0x06,0x06,0x3E,0x66,0x66,0x3B,0},
{0,0,0x1E,0x33,0x03,0x33,0x1E,0},{0x38,0x30,0x30,0x3E,0x33,0x33,0x6E,0},
{0,0,0x1E,0x33,0x3F,0x03,0x1E,0},{0x1C,0x36,0x06,0x0F,0x06,0x06,0x0F,0},
{0,0,0x6E,0x33,0x33,0x3E,0x30,0x1F},{0x07,0x06,0x36,0x6E,0x66,0x66,0x67,0},
{0x0C,0,0x0E,0x0C,0x0C,0x0C,0x1E,0},{0x30,0,0x30,0x30,0x30,0x33,0x33,0x1E},
{0x07,0x06,0x66,0x36,0x1E,0x36,0x67,0},{0x0E,0x0C,0x0C,0x0C,0x0C,0x0C,0x1E,0},
{0,0,0x33,0x7F,0x7F,0x6B,0x63,0},{0,0,0x1F,0x33,0x33,0x33,0x33,0},
{0,0,0x1E,0x33,0x33,0x33,0x1E,0},{0,0,0x3B,0x66,0x66,0x3E,0x06,0x0F},
{0,0,0x6E,0x33,0x33,0x3E,0x30,0x78},{0,0,0x3B,0x6E,0x66,0x06,0x0F,0},
{0,0,0x3E,0x03,0x1E,0x30,0x1F,0},{0x08,0x0C,0x3E,0x0C,0x0C,0x2C,0x18,0},
{0,0,0x33,0x33,0x33,0x33,0x6E,0},{0,0,0x33,0x33,0x33,0x1E,0x0C,0},
{0,0,0x63,0x6B,0x7F,0x7F,0x36,0},{0,0,0x63,0x36,0x1C,0x36,0x63,0},
{0,0,0x33,0x33,0x33,0x3E,0x30,0x1F},{0,0,0x3F,0x19,0x0C,0x26,0x3F,0},
{0x38,0x0C,0x0C,0x07,0x0C,0x0C,0x38,0},{0x18,0x18,0x18,0,0x18,0x18,0x18,0},
{0x07,0x0C,0x0C,0x38,0x0C,0x0C,0x07,0},{0x6E,0x3B,0,0,0,0,0,0},{0,0,0,0,0,0,0,0}};

static u16 font16[96][16];
static int fbit(const u8*g,int x,int y){
  if(x<0||x>7||y<0||y>7)return 0;return (g[y]>>x)&1;
}
void gfx_init(void){
  for(int c=0;c<96;c++){
    const u8*g=font8[c];
    for(int y=0;y<8;y++)for(int x=0;x<8;x++){
      int E=fbit(g,x,y),B=fbit(g,x,y-1),D=fbit(g,x-1,y),
          F=fbit(g,x+1,y),H=fbit(g,x,y+1);
      int e0=E,e1=E,e2=E,e3=E;
      if(B!=H&&D!=F){e0=(D==B)?D:E;e1=(B==F)?F:E;e2=(D==H)?D:E;e3=(H==F)?F:E;}
      font16[c][y*2]  |= (u16)((e0<<(x*2))|(e1<<(x*2+1)));
      font16[c][y*2+1]|= (u16)((e2<<(x*2))|(e3<<(x*2+1)));
    }
  }
}

static inline u32 blendpx(u32 s,u32 d,u32 a){
  if(a==255)return s&0xFFFFFF;
  if(!a)return d;
  u32 sr=(s>>16)&255,sg=(s>>8)&255,sb=s&255;
  u32 dr=(d>>16)&255,dg=(d>>8)&255,db=d&255;
  u32 ia=255-a;
  u32 r=(sr*a+dr*ia+128);r=(r+(r>>8))>>8;
  u32 g=(sg*a+dg*ia+128);g=(g+(g>>8))>>8;
  u32 b=(sb*a+db*ia+128);b=(b+(b>>8))>>8;
  return (r<<16)|(g<<8)|b;
}
static inline void px(surf_t*s,int x,int y,u32 c){
  u32 a=c>>24;
  if(x<0||y<0||x>=s->w||y>=s->h)return;
  u32*d=&s->px[y*s->w+x];
  if(a==255){*d=c|0xFF000000;return;}
  if(!a)return;
  if(!(*d>>24)){*d=c;return;}
  *d=blendpx(c,*d,a)|0xFF000000;
}
void gfx_fill(surf_t*s,int x,int y,int w,int h,u32 c){
  if(x<0){w+=x;x=0;}if(y<0){h+=y;y=0;}
  if(x+w>s->w)w=s->w-x;if(y+h>s->h)h=s->h-y;
  if(w<=0||h<=0)return;
  c|=0xFF000000;
  for(int j=0;j<h;j++){u32*d=s->px+(y+j)*s->w+x;for(int i=0;i<w;i++)d[i]=c;}
}
void gfx_blend(surf_t*s,int x,int y,int w,int h,u32 c){
  u32 a=c>>24;if(!a)return;
  if(x<0){w+=x;x=0;}if(y<0){h+=y;y=0;}
  if(x+w>s->w)w=s->w-x;if(y+h>s->h)h=s->h-y;
  if(w<=0||h<=0)return;
  for(int j=0;j<h;j++){u32*d=s->px+(y+j)*s->w+x;
    for(int i=0;i<w;i++)d[i]=blendpx(c,d[i],a);}
}
void gfx_blit(surf_t*d,int dx,int dy,surf_t*s,int sx,int sy,int w,int h,u32 ga){
  if(dx<0){sx-=dx;w+=dx;dx=0;}if(dy<0){sy-=dy;h+=dy;dy=0;}
  if(sx<0){w+=sx;dx-=sx;sx=0;}if(sy<0){h+=sy;dy-=sy;sy=0;}
  if(dx+w>d->w)w=d->w-dx;if(dy+h>d->h)h=d->h-dy;
  if(sx+w>s->w)w=s->w-sx;if(sy+h>s->h)h=s->h-sy;
  if(w<=0||h<=0||!ga)return;
  u32 g=ga+1;
  for(int j=0;j<h;j++){
    u32*dp=d->px+(dy+j)*d->w+dx;
    u32*sp=s->px+(sy+j)*s->w+sx;
    for(int i=0;i<w;i++){
      u32 c=sp[i];u32 a=((c>>24)*g)>>8;
      if(a==255)dp[i]=c&0xFFFFFF;
      else if(a)dp[i]=blendpx(c,dp[i],a);
    }
  }
}
void gfx_text(surf_t*s,int x,int y,const char*t,u32 c,int scale){
  int cx=x;
  for(;*t;t++){
    unsigned char ch=*t;
    if(ch=='\n'){y+=8*scale;cx=x;continue;}
    if(ch<32||ch>127){cx+=8*scale;continue;}
    if(scale==1){
      const u8*g=font8[ch-32];
      for(int r=0;r<8;r++)for(int b=0;b<8;b++)
        if(g[r]&(1<<b))px(s,cx+b,y+r,c);
    }else{
      int f=scale/2;if(f<1)f=1;
      const u16*g=font16[ch-32];
      for(int r=0;r<16;r++)for(int b=0;b<16;b++)
        if(g[r]&(1<<b))
          for(int fy=0;fy<f;fy++)for(int fx=0;fx<f;fx++)
            px(s,cx+b*f+fx,y+r*f+fy,c);
    }
    cx+=8*scale;
  }
}
int gfx_tw(const char*t,int scale){return (int)strlen(t)*8*scale;}
static void corner(surf_t*s,int cx,int cy,int r,int qx,int qy,u32 c){
  for(int y=0;y<=r;y++)for(int x=0;x<=r;x++){
    int d2=x*x+y*y;
    if(d2<=r*r)px(s,cx+qx*x,cy+qy*y,c);
  }
}
void gfx_round(surf_t*s,int x,int y,int w,int h,int r,u32 c){
  if(w<=0||h<=0)return;
  if(r>w/2)r=w/2;if(r>h/2)r=h/2;
  gfx_fill(s,x+r,y,w-2*r,r,c);
  gfx_fill(s,x,y+r,w,h-2*r,c);
  gfx_fill(s,x+r,y+h-r,w-2*r,r,c);
  corner(s,x+r,y+r,r,-1,-1,c);corner(s,x+w-r-1,y+r,r,1,-1,c);
  corner(s,x+r,y+h-r-1,r,-1,1,c);corner(s,x+w-r-1,y+h-r-1,r,1,1,c);
}
void gfx_circle(surf_t*s,int cx,int cy,int r,u32 c){
  for(int y=-r;y<=r;y++)for(int x=-r;x<=r;x++)
    if(x*x+y*y<=r*r)px(s,cx+x,cy+y,c);
}

static void hsv(int h,int s100,int v100,u32*rgb){
  h=((h%360)+360)%360;
  int region=h/60,f=(h%60)*255/60;
  int v=v100*255/100,p=v*(100-s100)/100,q=v*(100-s100*f/255)/100,
      t=v*(100-s100*(255-f)/255)/100;
  int r,g,b;
  switch(region){case 0:r=v;g=t;b=p;break;case 1:r=q;g=v;b=p;break;
    case 2:r=p;g=v;b=t;break;case 3:r=p;g=q;b=v;break;
    case 4:r=t;g=p;b=v;break;default:r=v;g=p;b=q;break;}
  *rgb=((u32)r<<16)|((u32)g<<8)|(u32)b;
}
void gfx_wallpaper(surf_t*s,int hue){
  u32 top,mid,bot;
  hsv(228+hue,62,30,&top);hsv(268+hue,55,52,&mid);hsv(18+hue,68,96,&bot);
  int gx=(int)(s->w*0.72),gy=(int)(s->h*0.60),gr=s->w/2;
  for(int y=0;y<s->h;y++){
    int t=y*255/s->h;u32 c1,c2;int f;
    if(t<128){c1=top;c2=mid;f=t*2;}else{c1=mid;c2=bot;f=(t-128)*2;}
    int r1=(c1>>16)&255,g1=(c1>>8)&255,b1=c1&255;
    int r2=(c2>>16)&255,g2=(c2>>8)&255,b2=c2&255;
    int r=(r1*(255-f)+r2*f)>>8,g=(g1*(255-f)+g2*f)>>8,b=(b1*(255-f)+b2*f)>>8;
    u32*row=s->px+y*s->w;
    for(int x=0;x<s->w;x++){
      int dx=x-gx,dy=y-gy;
      int d2=(dx*dx+dy*dy)/(gr*gr/256);
      int glow=d2<256?((256-d2)*(256-d2))>>10:0;
      int rr=r+glow*140/255,gg=g+glow*90/255,bb=b+glow*50/255;
      int dith=((x^y)&3)-1;
      rr+=dith;gg+=dith;bb+=dith;
      if(rr>255)rr=255;if(gg>255)gg=255;if(bb>255)bb=255;
      if(rr<0)rr=0;if(gg<0)gg=0;if(bb<0)bb=0;
      row[x]=((u32)rr<<16)|((u32)gg<<8)|(u32)bb;
    }
  }
}

static u32 gA[256*128],gB[256*128];
static int in_round(int ii,int jj,int rw,int rh,int r,u32 c){
  if(r<=0)return 1;
  if(ii<r&&jj<r&&(c&1))return (ii-r)*(ii-r)+(jj-r)*(jj-r)<=r*r;
  if(ii>=rw-r&&jj<r&&(c&2)){int a=ii-(rw-r-1);return a*a+(jj-r)*(jj-r)<=r*r;}
  if(ii<r&&jj>=rh-r&&(c&4)){int b=jj-(rh-r-1);return (ii-r)*(ii-r)+b*b<=r*r;}
  if(ii>=rw-r&&jj>=rh-r&&(c&8)){int a=ii-(rw-r-1),b=jj-(rh-r-1);return a*a+b*b<=r*r;}
  return 1;
}
void gfx_glass(surf_t*s,int x,int y,int w,int h,u32 tint,int r,u32 corn,int rx,int ry,int rw,int rh){
  if(x<0){w+=x;x=0;}if(y<0){h+=y;y=0;}
  if(x+w>s->w)w=s->w-x;if(y+h>s->h)h=s->h-y;
  if(w<=0||h<=0)return;
  int sw=(w+3)/4,sh=(h+3)/4;
  if(sw>256)sw=256;if(sh>128)sh=128;
  for(int j=0;j<sh;j++)for(int i=0;i<sw;i++){
    u32 rr=0,g=0,b=0,n=0;
    for(int yy=0;yy<4;yy++)for(int xx=0;xx<4;xx++){
      int sx=x+i*4+xx,sy=y+j*4+yy;
      if(sx>=x+w||sy>=y+h)continue;
      u32 c=s->px[sy*s->w+sx];rr+=(c>>16)&255;g+=(c>>8)&255;b+=c&255;n++;
    }
    if(!n)n=1;
    gA[j*sw+i]=(rr/n<<16)|(g/n<<8)|(b/n);
  }
  int rad=2;
  for(int j=0;j<sh;j++)for(int i=0;i<sw;i++){
    u32 rr=0,g=0,b=0,n=0;
    for(int k=-rad;k<=rad;k++){int ii=i+k;if(ii<0||ii>=sw)continue;
      u32 c=gA[j*sw+ii];rr+=(c>>16)&255;g+=(c>>8)&255;b+=c&255;n++;}
    gB[j*sw+i]=(rr/n<<16)|(g/n<<8)|(b/n);
  }
  for(int j=0;j<sh;j++)for(int i=0;i<sw;i++){
    u32 rr=0,g=0,b=0,n=0;
    for(int k=-rad;k<=rad;k++){int jj=j+k;if(jj<0||jj>=sh)continue;
      u32 c=gB[jj*sw+i];rr+=(c>>16)&255;g+=(c>>8)&255;b+=c&255;n++;}
    gA[j*sw+i]=(rr/n<<16)|(g/n<<8)|(b/n);
  }
  u32 ta=tint>>24,tr=(tint>>16)&255,tg=(tint>>8)&255,tb=tint&255;
  for(int j=0;j<h;j++)for(int i=0;i<w;i++){
    if(!in_round(x+i-rx,y+j-ry,rw,rh,r,corn))continue;
    int fx=i*256/4-128,fy=j*256/4-128;
    int ix=fx>>8,iy=fy>>8,tx=fx&255,ty=fy&255;
    int ix1=ix+1,iy1=iy+1;
    if(ix<0){ix=0;tx=0;}if(iy<0){iy=0;ty=0;}
    if(ix1>=sw){ix1=sw-1;tx=0;}if(iy1>=sh){iy1=sh-1;ty=0;}
    if(ix>=sw)ix=sw-1;if(iy>=sh)iy=sh-1;
    u32 c00=gA[iy*sw+ix],c10=gA[iy*sw+ix1],c01=gA[iy1*sw+ix],c11=gA[iy1*sw+ix1];
    int rr=0,g=0,b=0;
    for(int ch=0;ch<3;ch++){
      int s00=(c00>>(ch*8))&255,s10=(c10>>(ch*8))&255,
          s01=(c01>>(ch*8))&255,s11=(c11>>(ch*8))&255;
      int topv=(s00*(256-tx)+s10*tx)>>8,botv=(s01*(256-tx)+s11*tx)>>8;
      int v=(topv*(256-ty)+botv*ty)>>8;
      if(ch==2)rr=v;else if(ch==1)g=v;else b=v;
    }
    int avg=(rr+g+b)/3;
    rr=avg+(rr-avg)*14/10;g=avg+(g-avg)*14/10;b=avg+(b-avg)*14/10;
    if(rr>255)rr=255;if(g>255)g=255;if(b>255)b=255;
    if(rr<0)rr=0;if(g<0)g=0;if(b<0)b=0;
    u32 c=((u32)rr<<16)|((u32)g<<8)|(u32)b;
    s->px[(y+j)*s->w+x+i]=blendpx((ta<<24)|(tr<<16)|(tg<<8)|tb,c,ta);
  }
  for(int i=0;i<w;i++){
    if(in_round(x+i-rx,y-ry,rw,rh,r,corn))
      s->px[y*s->w+x+i]=blendpx(ARGB(70,255,255,255),s->px[y*s->w+x+i],70);
    if(in_round(x+i-rx,y+h-1-ry,rw,rh,r,corn))
      s->px[(y+h-1)*s->w+x+i]=blendpx(ARGB(40,0,0,0),s->px[(y+h-1)*s->w+x+i],40);
  }
}
static const char*cur_rows[CUR_H]={
"W...........","WW..........","WBW.........","WBBW........",
"WBBBW.......","WBBBBW......","WBBBBBW.....","WBBBBBBW....",
"WBBBBBBBW...","WBBBBBBBBW..","WBBBBBBBBBW.","WBBBBBWWWWW.",
"WBBWBBW.....","WBW.WBBW....","WW..WBBW....","W....WBBW...",
".....WBBW...","......WW...."};
void gfx_cursor(u32*dst,int pitch_px,int x,int y){
  for(int j=0;j<CUR_H;j++)for(int i=0;i<CUR_W;i++){
    char c=cur_rows[j][i];
    if(c=='.')continue;
    dst[(y+j)*pitch_px+x+i]=(c=='W')?RGB(255,255,255):RGB(10,10,14);
  }
}
