/* WaveOS desktop: draws straight to the framebuffer */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <poll.h>
#include <termios.h>
#include <time.h>
#include <math.h>
#include <dirent.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <sys/reboot.h>
#include <linux/fb.h>
#include <linux/kd.h>
#include "assets.h"

static struct fb_var_screeninfo vi; static struct fb_fix_screeninfo fi;
static unsigned char *fb,*wall; static unsigned *bb; static int W,H,ww,wh,mx,my,ru=1,mfd;
static struct termios old;
static unsigned *bg; static int ga=255,oy=0;
static int redraw;
static long long ms(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1000LL+t.tv_nsec/1000000;}
static float ease(float t){if(t>1)t=1; if(t<0)t=0; float u=t-1; return 1+u*u*(2.6f*u+1.6f);}
static float dt=16;
static float approach(float v,float to,float k){v+=(to-v)*(1-powf(1-k,dt/16)); if(v-to<0.5f&&to-v<0.5f) v=to; return v;}
#define T(r,e) (ru?(r):(e))

static void px(int x,int y,unsigned c,int a){
  y+=oy; if(a>255)a=255; if(ga<255) a=a*(ga>255?255:ga)>>8;
  if(x<0||y<0||x>=W||y>=H||a<=0) return;
  unsigned *p=&bb[y*W+x];
  if(a>=255){*p=c;return;}
  unsigned d=*p,k=a+(a>>7),n=256-k;
  *p=(((c&0xff00ff)*k+(d&0xff00ff)*n)>>8&0xff00ff)|(((c&0xff00)*k+(d&0xff00)*n)>>8&0xff00);
}
static void box(int x,int y,int w,int h,unsigned c,int a){
  for(int j=0;j<h;j++) for(int i=0;i<w;i++){
    int r=12; if(r>w/2) r=w/2; if(r>h/2) r=h/2; int dx=i<r?r-i:(i>=w-r?i-(w-r-1):0),dy=j<r?r-j:(j>=h-r?j-(h-r-1):0);
    if(dx*dx+dy*dy<=r*r) px(x+i,y+j,c,a);
  }
}
static const char *u8(const char *s,int *cp){
  unsigned char c=*s++;
  if(c<128) *cp=c;
  else if((c&0xE0)==0xC0){*cp=(c&31)<<6|(*s++&63);}
  else if((c&0xF0)==0xE0){*cp=(c&15)<<12;*cp|=(*s++&63)<<6;*cp|=*s++&63;}
  else *cp='?';
  return s;
}
static int tlen(const char *s){int n=0,c;while(*s){s=u8(s,&c);n++;}return n*10;}
static void text(int x,int y,const char *s,unsigned col){
  int cp;
  while(*s){
    s=u8(s,&cp); int g='?'-32;
    for(int i=0;i<NG;i++) if(glyph_cp[i]==cp){g=i;break;}
    for(int j=0;j<20;j++) for(int i=0;i<10;i++) px(x+i,y+j,col,glyphs[g*200+j*10+i]);
    x+=10;
  }
}
static void icon(const unsigned char *d,int x,int y){
  for(int j=0;j<72;j++) for(int i=0;i<72;i++){const unsigned char *p=d+(j*72+i)*4; px(x+i,y+j,p[0]<<16|p[1]<<8|p[2],p[3]);}
}
static void make_bg(void){
  bg=malloc((size_t)W*H*4);
  float k=1; if(wall){float a=(float)W/ww,b=(float)H/wh; k=a>b?a:b;}
  float ox=wall?(ww-W/k)/2:0,oyy=wall?(wh-H/k)/2:0;
  for(int y=0;y<H;y++) for(int x=0;x<W;x++){
    if(!wall){bg[y*W+x]=0x1a1845;continue;}
    float fx=ox+x/k,fy=oyy+y/k; int ix=fx,iy=fy; float dx=fx-ix,dy=fy-iy;
    int ix1=ix+1<ww?ix+1:ix,iy1=iy+1<wh?iy+1:iy; unsigned c=0;
    for(int n=0;n<3;n++){
      float v=wall[(iy*ww+ix)*3+n]*(1-dx)*(1-dy)+wall[(iy*ww+ix1)*3+n]*dx*(1-dy)+wall[(iy1*ww+ix)*3+n]*(1-dx)*dy+wall[(iy1*ww+ix1)*3+n]*dx*dy;
      c=c<<8|(unsigned)(v+0.5f);
    }
    bg[y*W+x]=c;
  }
}
static void background(void){
  memcpy(bb,bg,(size_t)W*H*4);
  int sa=ga,so=oy; ga=255; oy=0;
  box(8,8,W-16,36,0x0c0e2e,190); text(24,16,"WaveOS 4",0xffc0c8);
  char t[16]; time_t now=time(0); strftime(t,sizeof t,"%H:%M",localtime(&now)); text(W-80,16,t,0xffffff);
  ga=sa; oy=so;
}
static void flush(void){
  static const char *cur[]={"X","XX","X.X","X..X","X...X","X....X","X.....X","X......X","X...XXXXX","X..X","X.X","XX"};
  unsigned *save=malloc(12*10*4);
  for(int j=0;j<12;j++) for(int i=0;i<10;i++) if(mx+i<W&&my+j<H) save[j*10+i]=bb[(my+j)*W+mx+i];
  for(int j=0;j<12;j++) for(int i=0;cur[j][i];i++) px(mx+i,my+j,cur[j][i]=='X'?0:0xffffff,255);
  int bpp=vi.bits_per_pixel/8;
  static unsigned *shown; static int full=1;
  if(!shown) shown=malloc((size_t)W*H*4);
  if(redraw){full=1;redraw=0;}
  for(int y=0;y<H;y++){
    if(!full&&!memcmp(shown+y*W,bb+y*W,W*4)) continue;
    memcpy(shown+y*W,bb+y*W,W*4);
    unsigned char *d=fb+y*fi.line_length;
    if(bpp==4) memcpy(d,bb+y*W,W*4);
    else for(int x=0;x<W;x++){unsigned c=bb[y*W+x];
      if(bpp==3) memcpy(d+x*3,&c,3);
      else ((unsigned short*)d)[x]=(c>>8&0xF800)|(c>>5&0x7E0)|(c>>3&31);}
  }
  full=0;
  for(int j=0;j<12;j++) for(int i=0;i<10;i++) if(mx+i<W&&my+j<H) bb[(my+j)*W+mx+i]=save[j*10+i];
  free(save);
}
/* returns key byte, -1 for a mouse click, -2 for move/timeout */
static int input_t(int wait){
  struct pollfd p[2]={{0,POLLIN,0},{mfd,POLLIN,0}};
  if(poll(p,2,wait)<=0) return -2;
  if(p[0].revents&POLLIN){unsigned char c; if(read(0,&c,1)==1) return c;}
  if(p[1].revents&POLLIN){
    static int down; signed char m[3];
    do{
      if(read(mfd,m,3)!=3) break;
      mx+=m[1]; my-=m[2];
      mx=mx<0?0:mx>=W?W-1:mx; my=my<0?0:my>=H?H-1:my;
      int l=m[0]&1,click=l&&!down; down=l;
      if(click) return -1;
    }while(poll(&p[1],1,0)>0);
  }
  return -2;
}
static int hit(int x,int y,int w,int h){return mx>=x&&mx<x+w&&my>=y&&my<y+h;}
static void gfx(int on){
  ioctl(0,KDSETMODE,on?KD_GRAPHICS:KD_TEXT); redraw=1;
  if(on){struct termios t=old; t.c_lflag&=~(ICANON|ECHO); tcsetattr(0,TCSANOW,&t);}
  else tcsetattr(0,TCSANOW,&old);
}
/* list window: returns chosen row or -1 */
static int menu(const char *title,char items[][96],int n){
  int sel=0,w=W<760?W-40:720,x=(W-w)/2,y=70,rows=(H-190)/34; if(n<rows) rows=n;
  long long t0=ms(),t1=0; int res=-1; float hy=0;
  for(;;){
    float e=ease((ms()-t0)/190.0f); if(t1) e=1-ease((ms()-t1)/160.0f);
    int top=sel>=rows?sel-rows+1:0; float ty=(sel-top)*34; hy=approach(hy,ty,0.3f);
    ga=255; oy=0; background();
    ga=e*255; oy=(1-e)*40;
    box(x,y,w,rows*34+90,0x141638,235); text(x+20,y+16,title,0xffc0c8);
    box(x+12,y+48+(int)hy,w-24,30,0x6a55a8,255);
    for(int i=0;i<rows;i++) text(x+24,y+53+i*34,items[top+i],0xffffff);
    text(x+20,y+rows*34+60,T("Enter — выбрать, Esc — назад, W/S — вверх/вниз","Enter: select, Esc: back, W/S: up/down"),0x9a96c8);
    ga=255; oy=0; flush();
    if(t1&&ms()-t1>=160) return res;
    int moving=t1||ms()-t0<240||hy!=ty;
    int k=input_t(moving?16:5000);
    if(t1) continue;
    if(k==27){res=-1;t1=ms();}
    if(k=='w'&&sel>0) sel--;
    if(k=='s'&&sel<n-1) sel++;
    if(k=='\n'){res=n?sel:-1;t1=ms();}
    for(int i=0;i<rows;i++) if(hit(x+12,y+48+i*34,w-24,30)){
      if(k==-2&&moving==0) sel=top+i;
      if(k==-1){sel=res=top+i;t1=ms();}
    }
  }
}
static int ask(const char *title,char *out,int max,int secret){
  int len=0; out[0]=0; long long t0=ms();
  for(;;){
    int w=W<700?W-40:660,x=(W-w)/2;
    float e=ease((ms()-t0)/190.0f);
    ga=255; oy=0; background(); ga=e*255; oy=(1-e)*40; box(x,160,w,140,0x141638,235); text(x+20,180,title,0xffc0c8);
    box(x+20,220,w-40,32,0x2c2e60,255);
    char show[128]; for(int i=0;i<=len;i++) show[i]=secret&&i<len?'*':out[i];
    text(x+30,226,show,0xffffff); text(x+20,265,"Enter / Esc",0x9a96c8); ga=255; oy=0; flush();
    int k=input_t(ms()-t0<240?16:5000);
    if(k==27) return 0;
    if(k=='\n') return 1;
    if((k==127||k==8)&&len) out[--len]=0;
    else if(k>=32&&k<127&&len<max-1){out[len++]=k;out[len]=0;}
  }
}
static int lines(const char *cmd,char out[][96],int max){
  FILE *f=popen(cmd,"r"); int n=0; if(!f) return 0;
  while(n<max&&fgets(out[n],96,f)){out[n][strcspn(out[n],"\n")]=0; if(out[n][0]) n++;}
  pclose(f); return n;
}
/* runs a program without a shell and shows its output */
static void job(const char *title,char *const argv[]){
  int fd[2]; if(pipe(fd)) return;
  pid_t pid=fork();
  if(pid==0){int nul=open("/dev/null",O_RDONLY);dup2(nul,0);dup2(fd[1],1);dup2(fd[1],2);close(fd[0]);close(fd[1]);execvp(argv[0],argv);_exit(127);}
  close(fd[1]); fcntl(fd[0],F_SETFL,O_NONBLOCK);
  char log[14][96],cur[96]; int n=0,st=0,len=0,done=0; long long t0=ms();
  #define PUSH(x) do{ if(n==14){memmove(log,log+1,13*96);n--;} snprintf(log[n++],96,"%s",x);}while(0)
  for(;;){
    if(!done){
      int ex=waitpid(pid,&st,WNOHANG)==pid;
      char c; int budget=4000;
      while(budget--&&read(fd[0],&c,1)==1){
        if(c=='\n'){cur[len]=0; len=0; PUSH(cur);} else if(len<95) cur[len++]=c;
      }
      if(ex){done=1; PUSH(st?T("ОШИБКА. Нажмите Esc","FAILED. Press Esc"):T("Готово. Нажмите Esc","Done. Press Esc"));}
    }
    int w=W<760?W-40:720,x=(W-w)/2; float e=ease((ms()-t0)/190.0f);
    ga=255; oy=0; background(); ga=e*255; oy=(1-e)*40;
    box(x,70,w,390,0x141638,240); text(x+20,86,title,0xffc0c8);
    for(int i=0;i<n;i++){char s[96]; memcpy(s,log[i],96); if((w-40)/10<95) s[(w-40)/10]=0; text(x+20,120+i*22,s,0xffffff);}
    if(!done) for(int i=0;i<5;i++){float ph=sinf(ms()/140.0f-i*0.8f); box(x+20+i*22,430-(ph>0?ph*12:0),14,14,0xffc0c8,255);}
    else text(x+w-80,86,"[Esc]",0x9a96c8);
    ga=255; oy=0; flush();
    int k=input_t(done&&ms()-t0>240?5000:30);
    if(k==27||(done&&(k=='\n'||k==-1))) break;
  }
  close(fd[0]);
}
static void installer(void){
  static char d[16][96]; int n=lines("wave-disks",d,16);
  if(!n){static char e[1][96]; strcpy(e[0],T("Диски не найдены","No disks found")); menu("WaveOS",e,1); return;}
  int i=menu(T("Установка: выберите диск","Install: choose a disk"),d,n); if(i<0) return;
  char dev[32],ok[8],title[128]; sscanf(d[i],"%31s",dev);
  snprintf(title,sizeof title,T("ВСЁ на %s СОТРЁТСЯ! Введите YES","ALL of %s will be ERASED! Type YES"),dev);
  if(!ask(title,ok,sizeof ok,0)||strcmp(ok,"YES")) return;
  char *a[]={"wave-install",dev,ru?"ru":"en",0}; job(T("Установка WaveOS","Installing WaveOS"),a);
}
static void wifi(void){
  static char net[32][96]; int n=lines("wave-wifi scan",net,32);
  if(!n){static char e[1][96]; strcpy(e[0],T("Сети не найдены","No networks found")); menu("Wi-Fi",e,1); return;}
  int i=menu("Wi-Fi",net,n); if(i<0) return;
  char pass[64]; if(!ask(T("Пароль (пусто, если сеть открытая)","Password (empty if open)"),pass,sizeof pass,1)) return;
  char *a[]={"wave-wifi","connect",net[i],pass,0}; job("Wi-Fi",a);
}
static void compilers(void){char *a[]={"wave-compilers",0}; job(T("Компиляторы","Compilers"),a);}
static void settings(void){
  for(;;){
    static char it[4][96];
    strcpy(it[0],T("Язык: Русский","Language: English"));
    strcpy(it[1],"Wi-Fi"); strcpy(it[2],T("Скачать компиляторы","Download compilers"));
    strcpy(it[3],T("О системе","About"));
    int i=menu(T("Параметры","Settings"),it,4);
    if(i<0) return;
    if(i==0){ru=!ru; FILE *f=fopen("/etc/wave-lang","w"); if(f){fputs(ru?"ru":"en",f);fclose(f);}}
    if(i==1) wifi();
    if(i==2) compilers();
    if(i==3){static char a[8][96]; int n=lines("uname -sr; grep -m1 'model name' /proc/cpuinfo; grep MemTotal /proc/meminfo; ip -4 -o addr | cut -c1-60",a,8); menu("WaveOS",a,n);}
  }
}
static void fade_out(void){
  long long t0=ms(); unsigned *s=malloc((size_t)W*H*4); memcpy(s,bb,(size_t)W*H*4);
  for(float e=0;e<1;){ e=(ms()-t0)/190.0f; if(e>1)e=1;
    for(int i=0;i<W*H;i++){unsigned c=s[i]; int k=256*(1-e); bb[i]=((c&0xff00ff)*k>>8&0xff00ff)|((c&0xff00)*k>>8&0xff00);}
    flush(); }
  free(s);
}
static void big(int x,int y,const char *s,unsigned col,int z){
  for(;*s;s++,x+=10*z){ int g=*s-32;
    for(int j=0;j<20*z-z;j++) for(int i=0;i<10*z-z;i++){
      float fx=(float)i/z,fy=(float)j/z; int ix=fx,iy=fy; float dx=fx-ix,dy=fy-iy; const unsigned char *p=glyphs+g*200+iy*10+ix;
      px(x+i,y+j,col,p[0]*(1-dx)*(1-dy)+p[1]*dx*(1-dy)+p[10]*(1-dx)*dy+p[11]*dx*dy);
    }
  }
}
static void splash(void){
  long long t0=ms(),t;
  while((t=ms()-t0)<2800){
    for(int y=0;y<H;y++){unsigned c=(12+y*20/H)<<16|(13+y*10/H)<<8|(46+y*42/H); for(int x=0;x<W;x++) bb[y*W+x]=c;}
    ga=ease(t/600.0f)*255;
    big((W-320)/2,H/2-110,"WaveOS 4",0xffc0c8,4);
    for(int i=0;i<15;i++){
      float ph=(t/1100.0f+i/15.0f); ph-=(int)ph; float tri=ph<0.5f?ph*2:2-ph*2; float v=tri*tri*(3-2*tri);
      box(W/2-150+i*20,H/2+40-(int)(v*26),12,12,0xff9a8b,90+v*165);
    }
    ga=255; flush(); usleep(12000);
  }
  fade_out();
}
static void terminal(void){
  fade_out();
  gfx(0); printf("\033[2J\033[H%s\n","WaveOS terminal. Type exit to return to the desktop"); fflush(stdout);
  if(fork()==0){execl("/bin/sh","sh","-l",(char*)0);_exit(1);} wait(0); gfx(1);
}
static void power(int reboot_it){sync(); fade_out(); reboot(reboot_it?RB_AUTOBOOT:RB_POWER_OFF);}
static void browser(void){
  fade_out(); gfx(0); printf("\033[2J\033[H"); fflush(stdout); tcsetattr(0,TCSANOW,&old);
  if(fork()==0){execl("/usr/bin/wave-browser","wave-browser",(char*)0);_exit(1);} wait(0);
  if(access("/tmp/browser.log",F_OK)==0){static char e[8][96]; int n=lines("cat /tmp/browser.log",e,8); gfx(1); if(n) menu(T("Браузер не запустился","Browser failed"),e,n); return;}
  gfx(1);
}
static void drivers(void){
  static char f[32][96]; int n=lines("ls -1 /root/Downloads 2>/dev/null",f,32);
  if(!n){static char e[2][96]; strcpy(e[0],T("Папка загрузок пуста","Downloads folder is empty")); strcpy(e[1],T("Скачайте драйвер через браузер","Download a driver with the browser")); menu(T("Драйверы","Drivers"),e,2); return;}
  int i=menu(T("Установить драйвер","Install a driver"),f,n); if(i<0) return;
  char *a[]={"wave-driver",f[i],0}; job(T("Драйверы","Drivers"),a);
}
int main(int argc,char **argv){
  int f=open("/dev/fb0",O_RDWR); if(f<0){perror("fb0");return 1;}
  ioctl(f,FBIOGET_VSCREENINFO,&vi); ioctl(f,FBIOGET_FSCREENINFO,&fi);
  W=vi.xres;H=vi.yres; fb=mmap(0,fi.smem_len,PROT_READ|PROT_WRITE,MAP_SHARED,f,0);
  if(fb==MAP_FAILED){perror("mmap");return 1;}
  bb=malloc((size_t)W*H*4); mx=W/2; my=H/2;
  FILE *p=fopen("/usr/share/wave/wall.ppm","rb");
  if(p){ if(fscanf(p,"P6 %d %d 255",&ww,&wh)==2){fgetc(p); wall=malloc((size_t)ww*wh*3); if(fread(wall,3,(size_t)ww*wh,p)!=(size_t)ww*wh){free(wall);wall=0;}} fclose(p);}
  p=fopen("/etc/wave-lang","r"); if(p){char l[3]={0}; if(fread(l,1,2,p)==2) ru=strcmp(l,"en")!=0; fclose(p);}
  mfd=open("/dev/input/mice",O_RDONLY);
  tcgetattr(0,&old); gfx(1);
  make_bg();
  if(access("/tmp/wave.splash",F_OK)){splash(); close(open("/tmp/wave.splash",O_CREAT|O_WRONLY,0600));}
  const unsigned char *ic[]={ic_terminal,ic_browser,ic_install,ic_driver,ic_settings,ic_wifi,ic_code,ic_power};
  void (*fn[])(void)={terminal,browser,installer,drivers,settings,wifi,compilers};
  int sel=0,open_=0,ssel=0; float lift[8]={0},side=0,shy=0; long long t0=ms();
  long long last=ms();
  for(;;){
    long long now_=ms(); dt=now_-last; last=now_; if(dt>60)dt=60; if(dt<1)dt=1;
    const char *nm[]={T("Терминал","Terminal"),T("Браузер","Browser"),T("Установка","Install"),T("Драйверы","Drivers"),T("Параметры","Settings"),"Wi-Fi",T("Код","Code"),T("Питание","Power")};
    const char *sn[]={T("Выключить","Power off"),T("Перезагрузить","Reboot"),T("Терминал","Terminal"),T("Параметры","Settings"),"Wi-Fi"};
    const unsigned char *si[]={ic_power,ic_power,ic_terminal,ic_settings,ic_wifi};
    float e=ease((ms()-t0)/450.0f);
    int step=(W-24)/8<120?(W-24)/8:120,x0=(W-step*8)/2,y=H-140,pw=300,moving=(ms()-t0)<480;
    ga=255; oy=0; background();
    ga=e*255; oy=(1-e)*80;
    box(x0-10,y-14,step*8+20,128,0x0c0e2e,180);
    for(int i=0;i<8;i++){
      float to=(i==sel)?14:0; lift[i]=approach(lift[i],to,0.35f); if(lift[i]!=to) moving=1;
      int x=x0+i*step+(step-72)/2,l=lift[i]; box(x-8,y-8-l,88,88,0xffffff,l*6);
      icon(ic[i],x,y-l); text(x+36-tlen(nm[i])/2,y+84,nm[i],0xffffff);
    }
    ga=255; oy=0;
    float sto=open_?pw:0; side=approach(side,sto,0.32f); if(side!=sto) moving=1;
    float hto=ssel*84; shy=approach(shy,hto,0.4f); if(shy!=hto) moving=1;
    int sx=W-(int)side,sy=(H-5*84)/2;
    if(side>0){
      box(sx,52,pw+20,H-60,0x0c0e2e,235);
      box(sx+14,sy+(int)shy,pw-28,76,0x6a55a8,255);
      for(int i=0;i<5;i++){icon(si[i],sx+22,sy+i*84+2); text(sx+110,sy+i*84+28,sn[i],0xffffff);}
    }
    flush();
    int k=input_t(moving?16:5000),go=-1,act=-1;
    if(mx>=W-16&&k<0) open_=1;
    else if(open_&&mx<W-pw-20&&k==-2) open_=0;
    if(open_){
      if(k==27) open_=0;
      if(k=='w'&&ssel>0) ssel--;
      if(k=='s'&&ssel<4) ssel++;
      if(k=='\n') act=ssel;
      for(int i=0;i<5;i++) if(hit(sx+14,sy+i*84,pw-28,76)){ssel=i; if(k==-1) act=i;}
      if(k==-1&&mx<sx) open_=0;
    }else{
      if(k=='a'&&sel>0) sel--;
      if(k=='d'&&sel<7) sel++;
      if(k=='\t') sel=(sel+1)%8;
      if(k=='\n') go=sel;
      if(k>='1'&&k<='8') go=k-'1';
      for(int i=0;i<8;i++) if(hit(x0+i*step,y-18,step,122)){ if(k==-2||k==-1) sel=i; if(k==-1) go=i; }
    }
    if(go==7){open_=1; ssel=0;}
    else if(go>=0) fn[go]();
    if(act>=0){
      open_=0; side=0;
      if(act<2) power(act);
      else fn[act==2?0:act==3?4:5]();
    }
  }
}
