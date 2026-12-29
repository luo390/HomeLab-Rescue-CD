#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <signal.h>
#include <string.h>
#include <unistd.h>
#include <math.h>
#include <poll.h>
#include <ifaddrs.h>
#include <arpa/inet.h>
#include <net/if.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <X11/cursorfont.h>
#include <X11/extensions/shape.h>
#include <cairo-xlib.h>
#include "orbit-windows.h"

typedef struct _PangoLayout PangoLayout;
typedef struct _PangoFontDescription LayoutFont;
extern PangoLayout *pango_cairo_create_layout(cairo_t *);
extern LayoutFont *pango_font_description_from_string(const char *);
extern void pango_font_description_set_absolute_size(LayoutFont *, double);
extern void pango_layout_set_font_description(PangoLayout *,const LayoutFont *);
extern void pango_layout_get_pixel_size(PangoLayout *,int *,int *);
extern void pango_layout_set_text(PangoLayout *, const char *,int);
extern void pango_cairo_show_layout(cairo_t *, PangoLayout *);
extern void pango_cairo_layout_path(cairo_t *,PangoLayout *);
extern void pango_font_description_free(LayoutFont *);
extern void g_object_unref(void *);
typedef cairo_surface_t Surface;
typedef struct {Window w;Surface *s;int width,height,x,y,visible;} Plane;
static Display *display;
static Window rootwin;
static Cursor hand,arrow;
static int sw,sh,screen_id,composite;
static double unit;
static Plane desk,dock,menu;
static Surface *background,*logo,*star,*icons[7],*base;
static const int order[]={1,2,4,3,6,5};
static const char *label[]={"应用","光盘工作台","虚拟机镜像","运行状态","网络检查","终端","分区工具"};
static const char *idstr[]={"generic","01-guide","02-files","03-health","04-net","05-maint","06-disks"};
static const char *shortcut[]={"","Ctrl Alt H","Ctrl Alt I","Ctrl Alt U","","",""};
static int hot=-1,menu_mode,choice=-1,hover=-1,full,volume=-1,muted;
static double lastclick,laststart,menustart;
static char ip[80]="未连接",mem[40],clocktxt[32],datebuf[100],interface[64],memtotal[36],mixer[16];
#define INK 0x12243e
#define FROST 0xc8eaff
#define BRIGHT 0xf5f9ff
#define GOLD 0xffe1ac
#define PORTION(a) (((a)&255)/255.)
#define RGB(k) PORTION((k)>>16),PORTION((k)>>8),PORTION(k)
static double ms(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1000.+t.tv_nsec/1e6;}
static double ease(double t){double v=1-fmax(0,fmin(t,1));return 1-v*v*v;}
static int quietX(Display*d,XErrorEvent*ev){(void)d;(void)ev;return 0;}
static void color(cairo_t*c,unsigned k,double a){cairo_set_source_rgba(c,RGB(k),a);}
static void rounded(cairo_t*c,double x,double y,double w,double h,double r){
 cairo_new_sub_path(c);
 cairo_arc(c,x+w-r,y+r,r,-M_PI/2,0);cairo_arc(c,x+w-r,y+h-r,r,0,M_PI/2);
 cairo_arc(c,x+r,y+h-r,r,M_PI/2,M_PI);cairo_arc(c,x+r,y+r,r,M_PI,M_PI*1.5);cairo_close_path(c);
}
static void rect(cairo_t*c,double x,double y,double w,double h,double r,int k,double a){
 rounded(c,x,y,w,h,r);color(c,k,a);cairo_fill(c);
}
static void image_at(cairo_t*c,Surface*s,double x,double y,double w,double h,double alpha){
 cairo_save(c);cairo_translate(c,x,y);cairo_scale(c,w/cairo_image_surface_get_width(s),h/cairo_image_surface_get_height(s));
 cairo_set_source_surface(c,s,0,0);cairo_pattern_set_filter(cairo_get_source(c),CAIRO_FILTER_BEST);
 cairo_paint_with_alpha(c,alpha);cairo_restore(c);
}
static void title(cairo_t*c,const char *s,double x,double y,double size,int k,int center,int outline,double cap){
 cairo_save(c);
 PangoLayout*l=pango_cairo_create_layout(c);
 LayoutFont*f=pango_font_description_from_string(size>14.5&&size<18?"Sans Bold":"Sans");
 pango_font_description_set_absolute_size(f,1024*size);
 pango_layout_set_font_description(l,f);pango_layout_set_text(l,s,-1);
 int w,h;pango_layout_get_pixel_size(l,&w,&h);
 double shrink=(cap>0&&w>cap)?cap/w:1;
 cairo_translate(c,x-(center?w*shrink/2:0),y-h/2.);cairo_scale(c,shrink,1);
 if(outline){
  cairo_set_line_join(c,CAIRO_LINE_JOIN_ROUND);
  for(int i=2;i>0;--i){
   cairo_move_to(c,0,.85);pango_cairo_layout_path(c,l);
   cairo_set_line_width(c,i==2?4.8:2.45);color(c,0x071531,i==2?.26:.69);cairo_stroke(c);
  }
 }
 cairo_move_to(c,0,0);color(c,k,1);pango_cairo_show_layout(c,l);
 pango_font_description_free(f);g_object_unref(l);cairo_restore(c);
}
static void launch(const char *s){
 if(fork()==0){setsid();signal(SIGCHLD,SIG_DFL);execl("/bin/sh","sh","-c",s,(char*)0);_exit(127);}
}
static void open_app(int app){
 if(app<=0||app>6)return;
 char path[180],linebuf[1024];
 snprintf(path,sizeof path,"/usr/share/applications/homelab-%s.desktop",idstr[app]);
 FILE*f=fopen(path,"r");if(!f)return;
 while(fgets(linebuf,sizeof linebuf,f))if(!strncmp(linebuf,"Exec=",5)){
   linebuf[strcspn(linebuf,"\r\n")]=0;launch(linebuf+5);break;
 }
 fclose(f);laststart=ms();
}
static void read_state(void){
 FILE*f=fopen("/proc/meminfo","r");char linebuf[320];
 unsigned long total=0,avail=0;
 if(f){while(fgets(linebuf,sizeof linebuf,f)){
  sscanf(linebuf,"MemTotal: %lu",&total);sscanf(linebuf,"MemAvailable: %lu",&avail);
 }fclose(f);}
 snprintf(mem,sizeof mem,"%.1f GiB",(total-avail)/1048576.);
 snprintf(memtotal,sizeof memtotal,"%.1f GiB",total/1048576.);
 time_t now=time(NULL);struct tm local;localtime_r(&now,&local);
 strftime(clocktxt,sizeof clocktxt,"%H:%M",&local);strftime(datebuf,sizeof datebuf,"%Y-%m-%d    %H:%M   %Z",&local);
 struct ifaddrs *all;strcpy(ip,"未连接");interface[0]=0;
 char preferred[64]="";f=fopen("/proc/net/route","r");
 if(f){while(fgets(linebuf,sizeof linebuf,f)){unsigned long dst;
   char dev[64];if(sscanf(linebuf,"%63s %lx",dev,&dst)==2&&dst==0){strcpy(preferred,dev);break;}
 }fclose(f);}
 if(!getifaddrs(&all)){
  int best=0;
  for(struct ifaddrs*i=all;i;i=i->ifa_next){
   if(!i->ifa_addr||!(i->ifa_flags&IFF_UP)||(i->ifa_flags&IFF_LOOPBACK))continue;
   int af=i->ifa_addr->sa_family;if(af!=AF_INET&&af!=AF_INET6)continue;
   struct in6_addr *v6=&((struct sockaddr_in6*)i->ifa_addr)->sin6_addr;
   if(af==AF_INET6&&IN6_IS_ADDR_LINKLOCAL(v6))continue;
   int score=(af==AF_INET?4:1)+(!strcmp(preferred,i->ifa_name)?2:0);
   if(score<=best)continue;
   inet_ntop(af,af==AF_INET?(void*)&((struct sockaddr_in*)i->ifa_addr)->sin_addr:(void*)v6,ip,sizeof ip);
   snprintf(interface,sizeof interface,"%s",i->ifa_name);best=score;
  }freeifaddrs(all);
 }
}
static void get_volume(void){
 volume=-1;muted=0;
 const char *channels[]={"Master","PCM","Speaker","Headphone"};
 for(int i=0;i<4&&volume<0;i++){
  char cmd[85],b[192];
  snprintf(cmd,sizeof cmd,"LC_ALL=C amixer -M get %s 2>/dev/null",channels[i]);
  FILE*f=popen(cmd,"r");if(!f)continue;
  while(fgets(b,sizeof b,f)){
    char *p=strchr(b,'[');
    if(p&&strstr(p,"%]")&&sscanf(p,"[%d%%",&volume)==1){muted=strstr(b,"[off]")!=NULL;strcpy(mixer,channels[i]);}
  }pclose(f);
 }
}
static Plane makeplane(int x,int y,int w,int h,int overlay){
 Visual*v=DefaultVisual(display,screen_id);int depth=DefaultDepth(display,screen_id);
 XVisualInfo info;XSetWindowAttributes a={0};
 if(overlay&&composite&&XMatchVisualInfo(display,screen_id,32,TrueColor,&info)){v=info.visual;depth=32;}
 a.colormap=XCreateColormap(display,rootwin,v,AllocNone);
 a.override_redirect=True;a.border_pixel=0;a.background_pixel=0;
 a.event_mask=ExposureMask|ButtonPressMask|PointerMotionMask|LeaveWindowMask|KeyPressMask;
 a.cursor=overlay?hand:arrow;
 Window win=XCreateWindow(display,rootwin,x,y,w,h,0,depth,InputOutput,v,
  CWColormap|CWOverrideRedirect|CWEventMask|CWBorderPixel|CWBackPixel|CWCursor,&a);
 Atom kind=XInternAtom(display,overlay?"_NET_WM_WINDOW_TYPE_DOCK":"_NET_WM_WINDOW_TYPE_DESKTOP",False);
 XChangeProperty(display,win,XInternAtom(display,"_NET_WM_WINDOW_TYPE",False),XA_ATOM,32,PropModeReplace,(unsigned char*)&kind,1);
 XClassHint ch={"homelab-orbit","HomeLabOrbit"};XSetClassHint(display,win,&ch);XStoreName(display,win,"HomeLab Orbit");
 XFreeColormap(display,a.colormap);
 return (Plane){win,cairo_xlib_surface_create(display,win,v,w,h),w,h,x,y,0};
}
static void show_plane(Plane*p,int on){
 if(on==p->visible)return;
 if(on)XMapRaised(display,p->w);else XUnmapWindow(display,p->w);p->visible=on;
}
static void blit(Plane*p,Surface*s,int x,int y,int w,int h){
 cairo_t*c=cairo_create(p->s);cairo_rectangle(c,x,y,w,h);cairo_clip(c);
 cairo_set_operator(c,CAIRO_OPERATOR_SOURCE);cairo_set_source_surface(c,s,0,0);cairo_paint(c);
 cairo_destroy(c);cairo_surface_flush(p->s);
}
static Surface *buffer_for(Plane*p){
 Surface*b=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,p->width,p->height);
 if(!composite&&p!=&desk){
  cairo_t*c=cairo_create(b);cairo_set_source_surface(c,base,-p->x,-p->y);cairo_paint(c);cairo_destroy(c);
 }return b;
}
static double icon_y(int i){return (132+i*110)*unit;}
static int desk_hit(int x,int y){
 if(hypot(x-(sw-55*unit),y-(sh-50*unit))<36*unit)return 8;
 if(x>=14*unit&&x<114*unit)for(int i=0;i<6;i++)if(y>icon_y(i)-39*unit&&y<icon_y(i)+56*unit)return order[i];
 if(y>16*unit&&y<72*unit&&x>20*unit&&x<470*unit){
  if(x<206*unit)return 10;
  if(x<318*unit)return y<45*unit?11:12;
  if(x<397*unit)return 13;
  if(x<433*unit)return 14;
  return 15;
 }
 return -1;
}
static void render_desk(int mode){
 // The wallpaper stays cached. Only repaint the dashboard when status changes.
 int w=mode==1?ceil(485*unit):sw,h=mode==1?ceil(82*unit):sh;
 Surface*b=cairo_image_surface_create(CAIRO_FORMAT_RGB24,w,h);
 cairo_t*c=cairo_create(b);cairo_set_source_surface(c,base,0,0);cairo_paint(c);
 cairo_scale(c,unit,unit);
 image_at(c,logo,0,0,480,80,1);
 color(c,interface[0]?0x96f1ce:0xffb56c,1);
 cairo_arc(c,226.925,36.765,1.83,0,2*M_PI);cairo_fill(c);
 if(muted){cairo_set_line_width(c,2.3);color(c,GOLD,1);cairo_move_to(c,405,53);cairo_line_to(c,423,34);cairo_stroke(c);}
 title(c,strchr(ip,':')?"IPv6":ip,236,33.8,13.5,BRIGHT,0,1,85);
 title(c,mem,236,53.9,13.4,FROST,0,1,68);
 title(c,clocktxt,337,43.5,19.5,BRIGHT,0,1,58);
 if(mode!=1){
  for(int i=0;i<6;i++){
   int a=order[i];double cy=icon_y(i)/unit,sz=(a==hot?69:63);
   image_at(c,icons[a],64-sz/2,cy-sz/2,sz,sz,1);
   title(c,label[a],64,cy+42.5,14,BRIGHT,1,1,110);
  }
  double size=hot==8?87:80;
  image_at(c,star,sw/unit-55-size/2,sh/unit-50-size/2,size,size,1);
 }
 cairo_destroy(c);blit(&desk,b,0,0,w,h);cairo_surface_destroy(b);
}

static Task list[64],before[64];
static int nlist,nprev;
static double shiftstart,hovstart;
static int oldhover=-1;
static int posof(Task*t,int count,const char *key){
 for(int i=0;i<count;i++)if(!strcmp(t[i].key,key))return i;
 return -1;
}
static double step_for(int count){return fmin(64,(dock.width/unit-70)/fmax(count,1));}
static double xpos(int i,int n){return (i-(n-1)*.5)*step_for(n);}
static void render_dock(double now){
 double t=ease((now-shiftstart)/260),p=ease((now-hovstart)/130);
 if(full||(!nlist&&(!nprev||t>=1))){show_plane(&dock,0);return;}
 double s=unit,alpha=nprev==0?t:nlist==0?1-t:1;
 double bw=16+fmax(64,(1-t)*step_for(nprev)*nprev+t*step_for(nlist)*nlist);
 double cy=dock.height/s-53+70*(1-alpha);
 Surface*b=buffer_for(&dock);cairo_t*c=cairo_create(b);
 cairo_scale(c,s,s);cairo_translate(c,dock.width/s*.5,cy);cairo_scale(c,.88+.12*alpha,.88+.12*alpha);
 cairo_push_group(c);
 for(int i=6;i>=1;i--)rect(c,-bw/2-i,-33-i,bw+2*i,72+2*i,20+i,0x03132a,.044);
 cairo_pattern_t*fill=cairo_pattern_create_linear(0,-36,3,36);
 cairo_pattern_add_color_stop_rgba(fill,0,RGB(0x91adc6),.52);
 cairo_pattern_add_color_stop_rgba(fill,.28,RGB(0x455d83),.66);
 cairo_pattern_add_color_stop_rgba(fill,1,RGB(0x243856),.86);
 rounded(c,-bw/2,-36,bw,72,20);cairo_set_source(c,fill);cairo_fill_preserve(c);
 cairo_pattern_destroy(fill);color(c,0xe6f3ff,.77);cairo_set_line_width(c,1.1);cairo_stroke(c);
 rounded(c,-bw/2+1.8,-34.2,bw-3.6,68.4,18.4);color(c,BRIGHT,.24);cairo_set_line_width(c,.84);cairo_stroke(c);
 for(int i=0;i<nlist+nprev;i++){
  Task *a=i<nlist?&list[i]:&before[i-nlist];
  int j=posof(before,nprev,a->key);
  if(i>=nlist&&(posof(list,nlist,a->key)>=0||t>=1))continue;
  int gone=i>=nlist;
  double x=gone?xpos(j,nprev):j<0?xpos(i,nlist):(1-t)*xpos(j,nprev)+t*xpos(i,nlist);
  double show=gone?1-t:j<0?t:1;
  double over=gone?0:(hover==i?p:oldhover==i?1-p:0);
  double size=fmin(54,step_for(gone?nprev:nlist)*.88)*(.5+.5*show)*(1+.24*over);
  double y=(1-show)*18-3-11*over-(j<0?8*sin(M_PI*show):0);
  image_at(c,icons[a->app],x-size/2,y-size/2,size,size,show);
  double mark=a->active?12:4.6;
  rect(c,x-mark/2,24.6,mark,4.4,2.2,a->active?GOLD:0xe0ebff,show);
 }
 if(hover>=0&&hover<nlist){
  double x=xpos(hover,nlist);const char*name=list[hover].name;
  double w=fmax(60,fmin(178,strlen(name)*(list[hover].app?5.:8)+24));
  rect(c,x-w/2,-82,w,27,9,0x0c203a,.93);title(c,name,x,-68.5,13.3,BRIGHT,1,0,w-14);
 }
 cairo_pop_group_to_source(c);cairo_paint_with_alpha(c,alpha);cairo_destroy(c);
 XRectangle input={(short)((dock.width-bw*s)/2),(short)((cy-36)*s),(unsigned short)(bw*s),(unsigned short)(72*s)};
 XShapeCombineRectangles(display,dock.w,ShapeInput,0,0,&input,1,ShapeSet,Unsorted);
 if(!composite){XRectangle bound=input;if(hover>=0){bound.y-=50*s;bound.height+=50*s;}XShapeCombineRectangles(display,dock.w,ShapeBounding,0,0,&bound,1,ShapeSet,Unsorted);}
 show_plane(&dock,1);blit(&dock,b,0,0,dock.width,dock.height);cairo_surface_destroy(b);
}
static int sync_tasks(double now){
 Task curr[64];int was=full,count=get_tasks(display,rootwin,curr,&full);
 int changed=nlist!=count,active=0;
 for(int i=0;i<count&&!changed;i++){
  if(strcmp(list[i].key,curr[i].key))changed=1;
  if(curr[i].active!=list[i].active||strcmp(list[i].name,curr[i].name))active=1;
 }
 if(changed||was!=full){
  nprev=was?0:nlist;memcpy(before,list,nprev*sizeof(Task));
  nlist=count;shiftstart=now;hover=oldhover=-1;
 }
 memcpy(list,curr,count*sizeof(Task));
 if(changed||active||was!=full){
  if(count&&!full&&dock.visible)XRaiseWindow(display,dock.w);
  if(menu_mode)XRaiseWindow(display,menu.w);
  return 1;
 }
 return 0;
}
static int dock_item(double x){
 if(!nlist)return -1;
 int i=floor((x-dock.width/2.)/unit/step_for(nlist)+nlist*.5);
 return i>=0&&i<nlist?i:-1;
}
enum {MAIN=1,POWER,SHUT,RESTART,INFO,NET,RAM,TIMEP,AUDIO};
static int rows(void){
 return menu_mode==MAIN?7:menu_mode==POWER?3:(menu_mode==SHUT||menu_mode==RESTART||menu_mode==NET)?2:menu_mode==AUDIO?4:1;
}
static int menu_h(void){return menu_mode==MAIN?359:menu_mode==AUDIO?221:menu_mode==POWER?180:154;}
static int menu_hit(int x,int y){
 x=x/unit-12;y=y/unit-12;
 if(x<8||x>253||y<0||y>=menu_h())return -1;
 if(menu_mode==MAIN){
  if(y>=53&&y<278)return (int)((y-53)/37.5);
  return y>=292&&y<349?6:-1;
 }
 int off=menu_h()-12-rows()*35;
 return y<off||y>=menu_h()-12?-1:(y-off)/35;
}
static void render_menu(double now){
 if(!menu_mode)return;
 Surface*b=buffer_for(&menu);cairo_t*c=cairo_create(b);
 double a=ease((now-menustart)/155),h=menu_h();
 cairo_scale(c,unit,unit);cairo_translate(c,12,12+10*(1-a));
 cairo_push_group(c);
 for(int i=10;i>=1;i--)rect(c,-i,3-i,261+i*2,h+i*2,15+i,0x03152a,.033);
 cairo_pattern_t *bg=cairo_pattern_create_linear(0,0,237,h);
 cairo_pattern_add_color_stop_rgba(bg,0,RGB(0x253c5c),.99);
 cairo_pattern_add_color_stop_rgba(bg,1,RGB(0x101f36),.99);
 rounded(c,0,0,261,h,15);cairo_set_source(c,bg);cairo_fill_preserve(c);cairo_pattern_destroy(bg);
 color(c,FROST,.62);cairo_set_line_width(c,1);cairo_stroke(c);
 const char *head[]={"","应用菜单","电源","确认关机","确认重启","光盘工作台","网络","内存","时间","音量"};
 title(c,"✦",24,24,19,GOLD,1,0,19);
 title(c,head[menu_mode],44,24,15,BRIGHT,0,0,145);title(c,"SLAX",215,24,11,FROST,1,0,43);
 rect(c,16,47,229,1,.45,FROST,.3);
 if(menu_mode==MAIN){
  for(int i=0;i<6;i++){
   int k=order[i];double y=72+i*37.5;
   if(choice==i)rect(c,9,y-17,243,34,8,FROST,.16);
   image_at(c,icons[k],15,y-15.5,31,31,1);title(c,label[k],57,y,14,BRIGHT,0,0,112);
   title(c,shortcut[k],174,y,10.8,FROST,0,0,76);
  }
  rect(c,16,285,229,1,.45,FROST,.3);
  if(choice==6)rect(c,9,297,243,48,9,FROST,.14);
  cairo_save(c);cairo_translate(c,30,320);color(c,GOLD,1);cairo_set_line_width(c,1.85);cairo_arc(c,0,0,7,-1,4.14);cairo_move_to(c,0,-10);cairo_line_to(c,0,-1);cairo_stroke(c);cairo_restore(c);
  title(c,"电源",55,320,14,BRIGHT,0,0,112);title(c,"›",231,319,20,GOLD,1,0,15);
 }else{
  char subtitle[220]="";const char *item[4]={"返回",NULL,NULL,NULL};
  if(menu_mode==POWER){item[0]="重新启动";item[1]="关机";item[2]="返回";}
  if(menu_mode==SHUT||menu_mode==RESTART){strcpy(subtitle,"未保存的内容将丢失");item[0]="取消";item[1]=menu_mode==SHUT?"关机":"重新启动";}
  if(menu_mode==INFO)strcpy(subtitle,"HomeLab Rescue CD    1.4 D5");
  if(menu_mode==NET){snprintf(subtitle,sizeof subtitle,"%s  %s",interface,ip);item[0]="打开网络设置";item[1]="返回";}
  if(menu_mode==RAM)snprintf(subtitle,sizeof subtitle,"已用 %s    共 %s",mem,memtotal);
  if(menu_mode==TIMEP)strcpy(subtitle,datebuf);
  if(menu_mode==AUDIO){
   if(volume>=0)snprintf(subtitle,sizeof subtitle,"%s    %s %d%%",mixer,muted?"已静音":"",volume);
   else strcpy(subtitle,"未检测到可调音量的声卡");
   item[0]="减小音量      − 5%";item[1]="增大音量      + 5%";item[2]=muted?"取消静音":"静音";item[3]="返回";
  }
  title(c,subtitle,18,65,13,FROST,0,0,225);
  for(int i=0;i<rows();i++){
   double y=h-12-rows()*35+i*35+17.5;
   if(i==choice)rect(c,9,y-16,243,32,8,FROST,.16);
   title(c,item[i],23,y,14,menu_mode==AUDIO&&i<3&&volume<0?0x8495ac:BRIGHT,0,0,212);
  }
 }
 cairo_pop_group_to_source(c);cairo_paint_with_alpha(c,a);cairo_destroy(c);
 blit(&menu,b,0,0,menu.width,menu.height);cairo_surface_destroy(b);
}
static void popup(int type){
 XUngrabKeyboard(display,CurrentTime);XUngrabPointer(display,CurrentTime);
 menu_mode=type;choice=-1;
 if(!type){show_plane(&menu,0);return;}
 if(type==AUDIO){get_volume();render_desk(1);}
 int upper=type>=INFO||((type>=POWER&&type<=RESTART)&&menu.y<100);
 if(type==MAIN)upper=0;
 menu.x=upper?(int)(186*unit):sw-300*unit;
 menu.y=upper?72*unit:sh-(menu_h()+113)*unit;
 int nh=ceil((menu_h()+24)*unit);
 menu.height=nh;cairo_xlib_surface_set_size(menu.s,menu.width,nh);
 XMoveResizeWindow(display,menu.w,menu.x,menu.y,menu.width,nh);
 menustart=ms();show_plane(&menu,1);XRaiseWindow(display,menu.w);
 XGrabPointer(display,menu.w,False,ButtonPressMask|PointerMotionMask,GrabModeAsync,GrabModeAsync,None,arrow,CurrentTime);
 XGrabKeyboard(display,menu.w,False,GrabModeAsync,GrabModeAsync,CurrentTime);
 render_menu(menustart+2);
}
static void menu_action(int which){
 int m=menu_mode;
 if(which<0||which>=rows()){popup(0);return;}
 if(m==MAIN&&which==6){popup(POWER);return;}
 if(m==POWER){popup(which==0?RESTART:which==1?SHUT:0);return;}
 if(m==AUDIO&&which<3){
  if(volume>=0){
   char cmd[128];snprintf(cmd,sizeof cmd,"amixer -q -M set %s %s 2>/dev/null",mixer,which==0?"5%-":which==1?"5%+":"toggle");
   int rc=system(cmd);(void)rc;get_volume();render_menu(ms());render_desk(1);
  }return;
 }
 popup(0);
 if(m==MAIN)open_app(order[which]);
 if(m==NET&&which==0)launch("exec connman-gtk");
 if(m==RESTART&&which==1)launch("exec /usr/bin/fblogout restart");
 if(m==SHUT&&which==1)launch("exec /usr/bin/fblogout shutdown");
}

static void resize_screen(int w,int h){
 if(desk.w){
  popup(0);
  for(int k=0;k<3;k++){Plane*p=k==0?&desk:k==1?&dock:&menu;cairo_surface_destroy(p->s);XDestroyWindow(display,p->w);}
  cairo_surface_destroy(base);
 }
 sw=w;sh=h;unit=fmax(.55,fmin(sh/800.,sw/1000.));
 if(unit>1&&sh<1180)unit=fmin(1.15,unit);
 int dw=fmin(w,ceil(unit*720)),dh=ceil(unit*160);
 desk=makeplane(0,0,w,h,0);dock=makeplane((w-dw)/2,h-dh,dw,dh,1);
 menu=makeplane(0,h,ceil(285*unit),ceil(383*unit),1);
 base=cairo_image_surface_create(CAIRO_FORMAT_RGB24,w,h);
 cairo_t*c=cairo_create(base);
 int iw=cairo_image_surface_get_width(background),ih=cairo_image_surface_get_height(background);
 double sc=fmax((double)w/iw,(double)h/ih);
 image_at(c,background,(w-iw*sc)/2,(h-ih*sc)/2,iw*sc,ih*sc,1);cairo_destroy(c);
 XLowerWindow(display,desk.w);XMapWindow(display,desk.w);desk.visible=1;
 render_desk(0);render_dock(ms());
}
static void click_desk(XButtonEvent e){
 int a=desk_hit(e.x,e.y);
 if(e.button==3||a==8){popup(MAIN);return;}
 if(a>0&&a<7&&e.button==1&&ms()-laststart>420){open_app(a);return;}
 if(a==10)popup(INFO);if(a==11)popup(NET);if(a==12)popup(RAM);if(a==13)popup(TIMEP);
 if(a==14){popup(AUDIO);if(e.button==4||e.button==5)menu_action(e.button==4);}
 if(a==15){menu.y=0;popup(POWER);}
}
int main(void){
 signal(SIGCHLD,SIG_IGN);
 if(!(display=XOpenDisplay(NULL)))return 1;
 screen_id=DefaultScreen(display);rootwin=DefaultRootWindow(display);
 XSetErrorHandler(quietX);XSelectInput(display,rootwin,StructureNotifyMask|PropertyChangeMask);
 hand=XCreateFontCursor(display,XC_hand2);arrow=XCreateFontCursor(display,XC_left_ptr);
 composite=XGetSelectionOwner(display,XInternAtom(display,"_NET_WM_CM_S0",False))!=None;
 if(chdir("/opt/homelab"))return 2;
 background=cairo_image_surface_create_from_png("sky.png");logo=cairo_image_surface_create_from_png("orbit.png");star=cairo_image_surface_create_from_png("start.png");
 if(cairo_surface_status(background))return 3;
 for(int i=0;i<7;i++){char path[80];snprintf(path,sizeof path,"icons/%s.png",idstr[i]);icons[i]=cairo_image_surface_create_from_png(path);}
 if(chdir(getenv("HOME")?getenv("HOME"):"/"))return 4;
 read_state();resize_screen(DisplayWidth(display,screen_id),DisplayHeight(display,screen_id));
 double nextcheck=0,update=0,lastanim=0,lastmenu=0;
 struct pollfd poller={ConnectionNumber(display),POLLIN,0};
 for(;;){
  int dirty=0;double now=ms();
  while(XPending(display)){
   XEvent e;XNextEvent(display,&e);Window win=e.xany.window;
   if(e.type==ConfigureNotify&&win==rootwin&&(sw!=e.xconfigure.width||sh!=e.xconfigure.height)){
    resize_screen(e.xconfigure.width,e.xconfigure.height);
   }else if(e.type==PropertyNotify&&win==rootwin){nextcheck=fmin(nextcheck,now+36);}
   else if(e.type==Expose&&e.xexpose.count==0){
    if(win==desk.w)render_desk(0);
    if(win==dock.w)dirty=1;
    if(win==menu.w)render_menu(ms());
   }else if(e.type==MotionNotify||e.type==LeaveNotify){
    int leave=e.type==LeaveNotify;
    if(win==desk.w){
     int target=leave?-1:desk_hit(e.xmotion.x,e.xmotion.y);
     if(target!=hot){
      int previous=hot;hot=target;XDefineCursor(display,desk.w,hot>0?hand:arrow);
      if((hot>0&&hot<10)||(previous>0&&previous<10))render_desk(0);
     }
    }else if(win==dock.w){
     int i=leave?-1:dock_item(e.xmotion.x);if(hover!=i){oldhover=hover;hover=i;hovstart=ms();dirty=1;}
    }else if(win==menu.w&&menu_mode&&!leave){
     int i=menu_hit(e.xmotion.x,e.xmotion.y);
     if(i!=choice){choice=i;render_menu(ms());}
    }
   }else if(e.type==ButtonPress){
    if(menu_mode){menu_action(e.xbutton.button==1?menu_hit(e.xbutton.x_root-menu.x,e.xbutton.y_root-menu.y):-1);continue;}
    if(win==desk.w)click_desk(e.xbutton);
    if(win==dock.w&&e.xbutton.button==1&&ms()-lastclick>120){
      int i=dock_item(e.xbutton.x);if(i>=0){switch_task(display,rootwin,list[i]);nextcheck=now+24;lastclick=ms();}
    }
   }else if(e.type==KeyPress&&menu_mode){
    KeySym sym=XLookupKeysym(&e.xkey,0);
    if(sym==XK_Escape)popup(0);
    if(sym==XK_Down||sym==XK_Up){choice=(choice+(sym==XK_Down?1:rows()-1))%rows();render_menu(ms());}
    if(sym==XK_Return||sym==XK_KP_Enter)menu_action(choice);
   }
  }
  now=ms();
  if(now>=nextcheck){dirty|=sync_tasks(now);nextcheck=now+350;if(full&&menu_mode)popup(0);}
  if(now>=update){
    char status[168],after[168];snprintf(status,sizeof status,"%s%s%s",clocktxt,ip,mem);
    read_state();snprintf(after,sizeof after,"%s%s%s",clocktxt,ip,mem);
    if(strcmp(status,after))render_desk(1);
    if(menu_mode==NET||menu_mode==RAM||menu_mode==TIMEP)render_menu(now);
    update=now+3000;
  }
  if(dirty||lastanim<shiftstart+260||lastanim<hovstart+130){render_dock(now);lastanim=now;}
  if(menu_mode&&lastmenu<menustart+155){render_menu(now);lastmenu=now;}
  int animate=now<shiftstart+260||now<hovstart+130||(menu_mode&&now<menustart+155);
  XFlush(display);
  if(!XPending(display))poll(&poller,1,animate?16:fmax(1,fmin(350,nextcheck-ms())));
 }
}

