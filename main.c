#include <pspkernel.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <pspdebug.h>
#include <pspaudio.h>
#include <pspiofilemgr.h>
#include <pspiofilemgr_fcntl.h>
#include <pspiofilemgr_stat.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

PSP_MODULE_INFO("PSP Button Checker", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);
#define BG 0xff18120d
#define WHITE 0xffeee9dc
#define MUTED 0xff8d8278
#define AQUA 0xffffd78b
#define GREEN 0xff70ed79
#define AMBER 0xff58c6ff
#define RED 0xff7373ff
#define ALL_BUTTONS (PSP_CTRL_UP|PSP_CTRL_DOWN|PSP_CTRL_LEFT|PSP_CTRL_RIGHT|PSP_CTRL_LTRIGGER|PSP_CTRL_RTRIGGER|PSP_CTRL_TRIANGLE|PSP_CTRL_CIRCLE|PSP_CTRL_CROSS|PSP_CTRL_SQUARE|PSP_CTRL_SELECT|PSP_CTRL_START)
#define ALL_SYSTEM (PSP_CTRL_VOLUP|PSP_CTRL_VOLDOWN|PSP_CTRL_SCREEN|PSP_CTRL_NOTE)
#define SAVE_KEYS (PSP_CTRL_START|PSP_CTRL_SELECT)
#define MANUAL_KEYS (PSP_CTRL_LTRIGGER|PSP_CTRL_RTRIGGER|PSP_CTRL_SELECT)

typedef struct { unsigned mask; const char *name; int x,y; } Button;
static const Button buttons[] = {
 {PSP_CTRL_LTRIGGER,"L",4,5}, {PSP_CTRL_RTRIGGER,"R",54,5},
 {PSP_CTRL_UP,"UP",12,8}, {PSP_CTRL_LEFT,"LEFT",1,11},
 {PSP_CTRL_RIGHT,"RIGHT",23,11}, {PSP_CTRL_DOWN,"DOWN",12,14},
 {PSP_CTRL_TRIANGLE,"TRIANGLE",49,8}, {PSP_CTRL_SQUARE,"SQUARE",38,11},
 {PSP_CTRL_CIRCLE,"CIRCLE",56,11}, {PSP_CTRL_CROSS,"CROSS",49,14},
 {PSP_CTRL_SELECT,"SELECT",22,17}, {PSP_CTRL_START,"START",36,17}
};
static const Button sysbuttons[]={
 {PSP_CTRL_VOLUP,"VOL+",12,19},{PSP_CTRL_VOLDOWN,"VOL-",25,19},
 {PSP_CTRL_SCREEN,"LCD",38,19},{PSP_CTRL_NOTE,"NOTE",51,19}
};
static unsigned seen=0,sys_seen=0,raw_now=0;
static int xmin=255,xmax=0,ymin=255,ymax=0,xnow=128,ynow=128;
static int manual[4]={0,0,0,0}, page=0, selected=0;
static int tone_channel=-1;
static short tone[1024] __attribute__((aligned(64)));
static char save_status[68]="Hold START+SELECT 1.2s to save BMP + TXT";
static volatile int quitting=0;
static int exit_callback(int a,int b,void*c){(void)a;(void)b;(void)c;quitting=1;return 0;}
static int callback_thread(SceSize a,void*b){(void)a;(void)b;int cb=sceKernelCreateCallback("Home exit",exit_callback,NULL);if(cb>=0)sceKernelRegisterExitCallback(cb);sceKernelSleepThreadCB();return 0;}
static void setup_callbacks(void){int t=sceKernelCreateThread("Home callback",callback_thread,0x11,0xFA0,0,0);if(t>=0)sceKernelStartThread(t,0,NULL);}
static void at(int x,int y,unsigned c,const char*s){pspDebugScreenSetXY(x,y);pspDebugScreenSetTextColor(c);pspDebugScreenPrintf("%s",s);}
static void line(int y,unsigned c,const char*s){char b[67];snprintf(b,sizeof(b),"%-64.64s",s);at(1,y,c,b);}
static int count_bits(unsigned u){int n=0;while(u){u&=u-1;++n;}return n;}
static void draw_button(const Button*b,unsigned now,unsigned bits){char s[20];unsigned c=(now&b->mask)?GREEN:((bits&b->mask)?AMBER:MUTED);snprintf(s,sizeof(s),"[%c%-8s]",(now&b->mask)?'*':((bits&b->mask)?'+':' '),b->name);at(b->x,b->y,c,s);}
static const char *manual_name(int m){return m==1?"CONFIRMED":m==2?"ISSUE":"UNVERIFIED";}
static const char *raw_name(unsigned flag){return (sys_seen&flag)?"DETECTED":"NOT DETECTED / MAY BE FILTERED";}
static void draw_grid(unsigned x,unsigned y){
 enum{W=19,H=7};int px=(int)(x*(W-1)+127)/255,py=(int)(y*(H-1)+127)/255;
 for(int row=0;row<H;row++){char s[W+3];s[0]='|';s[W+1]='|';s[W+2]=0;for(int col=0;col<W;col++)s[col+1]=(col==px&&row==py)?'@':(col==W/2&&row==H/2)?'+':'.';at(3,22+row,WHITE,s);}
}
static void main_screen(void){
 char b[68];at(2,0,AQUA,"PSP BUTTON CHECKER v1.1");snprintf(b,sizeof(b),"TESTED %02d/12 %s",count_bits(seen),(seen==ALL_BUTTONS)?"ALL OK":"      ");at(42,0,seen==ALL_BUTTONS?GREEN:WHITE,b);
 at(2,2,WHITE,"*=pressed  +=detected  M=manual OK  !=manual issue");
 line(3,MUTED,"SYSTEM ?: unverified or firmware-filtered; manual check below.");
 at(24,5,AQUA,"DIGITAL BUTTONS");for(unsigned i=0;i<sizeof(buttons)/sizeof(buttons[0]);++i)draw_button(&buttons[i],raw_now,seen);
 at(2,19,AQUA,"SYSTEM");
 for(int i=0;i<4;i++){unsigned bit=sysbuttons[i].mask;char mark=(raw_now&bit)?'*':manual[i]==2?'!':(sys_seen&bit)?'+':manual[i]==1?'M':'?';snprintf(b,sizeof(b),"[%c%-5s]",mark,sysbuttons[i].name);at(sysbuttons[i].x,19,mark=='*'||mark=='M'?GREEN:mark=='+'?AMBER:mark=='!'?RED:MUTED,b);}
 at(2,20,AQUA,"ANALOG STICK");draw_grid(xnow,ynow);
 at(28,22,WHITE,"Raw position (0..255)");
 snprintf(b,sizeof(b),"X %3d  Y %3d  (center ~128)",xnow,ynow);at(28,23,GREEN,b);
 at(28,25,WHITE,"Min / Max since start");snprintf(b,sizeof(b),"X %3d/%3d   Y %3d/%3d",xmin,xmax,ymin,ymax);at(28,26,WHITE,b);
 snprintf(b,sizeof(b),"Raw mask: %08X",raw_now);at(28,28,MUTED,b);
 line(29,AMBER,"Hold L+R+SELECT 1.2s: system button checks");
 line(30,WHITE,"HOME: exit | START + SELECT held: save on release");
 line(32,AQUA,save_status);
}
static void manual_screen(void){
 at(2,0,AQUA,"SYSTEM BUTTON CHECKS");line(2,WHITE,"Official firmware may hide system-button inputs.");
 line(3,MUTED,"No detected bit is NOT proof of a defective button.");
 char b[68];for(int i=0;i<4;i++){snprintf(b,sizeof(b),"%c %-7s raw:%-4s manual:%s",selected==i?'>':' ',sysbuttons[i].name,(sys_seen&sysbuttons[i].mask)?"YES":"--",manual_name(manual[i]));line(6+i*2,selected==i?AQUA:WHITE,b);}
 const char *h[]={"Press volume +; check system indicator or tone level.","Press volume -; check system indicator or tone level.","Press screen button; check actual brightness changes.","Press note; check sound mode/mute (headphones if needed)."};
 line(16,WHITE,h[selected]);line(18,MUTED,"Check the physical response yourself before marking.");
 line(20,GREEN,"O = works   X = issue   Triangle = clear / unverified");
 line(22,WHITE,"Left / Right: choose button    SELECT: return");
 line(24,tone_channel>=0?AMBER:WHITE,tone_channel>=0?"Square: stop quiet audio test tone":"Square: play quiet audio test tone");
 line(26,MUTED,"Tone does not modify system volume or brightness.");
 line(30,AQUA,"Manual results are separate from automatically detected bits.");
}
static void tone_stop(void){if(tone_channel>=0){sceAudioChRelease(tone_channel);tone_channel=-1;}}
static void tone_start(void){for(int i=0;i<1024;i++){int p=i%100;tone[i]=(short)((p<50?p-25:75-p)*80);}tone_channel=sceAudioChReserve(-1,1024,PSP_AUDIO_FORMAT_MONO);}
static int write_all(int fd,const void*b,int n){const uint8_t*p=b;while(n>0){int q=sceIoWrite(fd,p,n);if(q<=0)return 0;n-=q;p+=q;}return 1;}
static void le16(uint8_t*b,unsigned v){b[0]=(uint8_t)v;b[1]=(uint8_t)(v>>8);}
static void le32(uint8_t*b,unsigned v){for(int i=0;i<4;i++)b[i]=(uint8_t)(v>>(8*i));}
static int bmp_write(int fd){
 void *ptr=NULL;int pitch=0,fmt=0;if(sceDisplayGetFrameBuf(&ptr,&pitch,&fmt,PSP_DISPLAY_SETBUF_IMMEDIATE)<0||!ptr||pitch<480||pitch>2048||fmt<0||fmt>3)return 0;
 enum{W=480,H=272,ROW=W*3};uint8_t head[54]={0},row[ROW];head[0]='B';head[1]='M';le32(head+2,54+ROW*H);le32(head+10,54);le32(head+14,40);le32(head+18,W);le32(head+22,H);le16(head+26,1);le16(head+28,24);le32(head+34,ROW*H);
 if(!write_all(fd,head,54))return 0;
 for(int y=H-1;y>=0;y--){for(int x=0;x<W;x++){
  unsigned r,g,b;unsigned off=(unsigned)y*(unsigned)pitch+x;
  if(fmt==PSP_DISPLAY_PIXEL_FORMAT_8888){unsigned v=((volatile const uint32_t*)ptr)[off];r=v&255;g=(v>>8)&255;b=(v>>16)&255;}
  else{unsigned v=((volatile const uint16_t*)ptr)[off];if(fmt==PSP_DISPLAY_PIXEL_FORMAT_565){r=(v&31)*255/31;g=((v>>5)&63)*255/63;b=((v>>11)&31)*255/31;}else if(fmt==PSP_DISPLAY_PIXEL_FORMAT_5551){r=(v&31)*255/31;g=((v>>5)&31)*255/31;b=((v>>10)&31)*255/31;}else{r=(v&15)*17;g=((v>>4)&15)*17;b=((v>>8)&15)*17;}}
  row[3*x]=(uint8_t)b;row[3*x+1]=(uint8_t)g;row[3*x+2]=(uint8_t)r;
 }if(!write_all(fd,row,ROW))return 0;}return 1;
}
static int report_write(int fd){
 char b[256];int n=snprintf(b,sizeof(b),"PSP Button Checker v1.1\r\nStandard buttons: %d/12 detected\r\n",count_bits(seen));if(n<0||n>=(int)sizeof(b)||!write_all(fd,b,n))return 0;
 for(unsigned i=0;i<sizeof(buttons)/sizeof(buttons[0]);i++){n=snprintf(b,sizeof(b),"%-10s %s\r\n",buttons[i].name,(seen&buttons[i].mask)?"DETECTED":"UNVERIFIED");if(n<0||n>=(int)sizeof(b)||!write_all(fd,b,n))return 0;}
 n=snprintf(b,sizeof(b),"\r\nAnalog raw X=%d Y=%d\r\nX min=%d max=%d; Y min=%d max=%d\r\nRaw mask=%08X\r\n",xnow,ynow,xmin,xmax,ymin,ymax,raw_now);if(n<0||n>=(int)sizeof(b)||!write_all(fd,b,n))return 0;
 for(int i=0;i<4;i++){n=snprintf(b,sizeof(b),"%s raw=%s; manual=%s\r\n",sysbuttons[i].name,raw_name(sysbuttons[i].mask),manual_name(manual[i]));if(n<0||n>=(int)sizeof(b)||!write_all(fd,b,n))return 0;}
 static const char note[]="\r\nSystem button raw absence may be due to firmware filtering. Manual results are user observations, not automatic testing. Analog range is measured, not a pass/fail threshold.\r\n";
 return write_all(fd,note,sizeof(note)-1);
}
static void save_result(void){
 const char *dir="results";SceIoStat st;sceIoMkdir(dir,0777);if(sceIoGetstat(dir,&st)<0||!FIO_S_ISDIR(st.st_mode)){snprintf(save_status,sizeof(save_status),"SAVE FAILED: cannot open results folder");return;}
 char txt[64],bmp[64];int i,t=-1,m=-1;
 for(i=1;i<=9999;i++){
  snprintf(txt,sizeof(txt),"results/test_%04d.txt",i);snprintf(bmp,sizeof(bmp),"results/test_%04d.bmp",i);
  if(sceIoGetstat(txt,&st)>=0||sceIoGetstat(bmp,&st)>=0)continue;
  t=sceIoOpen(txt,PSP_O_WRONLY|PSP_O_CREAT|PSP_O_EXCL,0666);if(t<0){snprintf(save_status,sizeof(save_status),"SAVE FAILED: cannot create report");return;}
  m=sceIoOpen(bmp,PSP_O_WRONLY|PSP_O_CREAT|PSP_O_EXCL,0666);break;
 }
 if(t<0){snprintf(save_status,sizeof(save_status),"SAVE FAILED: no free result number");return;}
 char result_label[64];snprintf(result_label,sizeof(result_label),"Result %04d - button and analog observations",i);line(32,AQUA,result_label);
 int ok=report_write(t);if(sceIoClose(t)<0)ok=0;int im=0;
 if(m>=0){im=bmp_write(m);if(sceIoClose(m)<0)im=0;}
 if(ok&&im)snprintf(save_status,sizeof(save_status),"Saved results/test_%04d.bmp and .txt",i);
 else snprintf(save_status,sizeof(save_status),"SAVE PARTIAL %04d: TXT %s BMP %s",i,ok?"OK":"ERROR",im?"OK":"ERROR");
}
int main(void){
 setup_callbacks();pspDebugScreenInit();pspDebugScreenSetBackColor(BG);pspDebugScreenSetTextColor(WHITE);pspDebugScreenClear();pspDebugScreenEnableBackColor(1);pspDebugScreenClearLineDisable();
 sceCtrlSetSamplingCycle(0);sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
 SceCtrlData pad={0};unsigned old=0;uint64_t held=0,manual_held=0;int save_armed=0,page_armed=0;unsigned frame=0;
 while(!quitting){
  sceDisplayWaitVblankStart();if(sceCtrlPeekBufferPositive(&pad,1)<=0)continue;
  raw_now=pad.Buttons;
#ifdef BUTTON_CHECKER_SMOKE
  /* Isolated emulator-only synthetic controls exercise the real gesture path. */
  raw_now=0;
  if(frame==30)raw_now=ALL_BUTTONS|PSP_CTRL_VOLUP;
  if((frame>=50&&frame<145)||(frame>=170&&frame<265)||(frame>=520&&frame<615))raw_now=SAVE_KEYS;
  if(frame>=300&&frame<395)raw_now=MANUAL_KEYS;
  if(frame==410||frame==418)raw_now=PSP_CTRL_CIRCLE;
  if(frame==412||frame==416)raw_now=PSP_CTRL_RIGHT;
  if(frame==414)raw_now=PSP_CTRL_CROSS;
  if(frame==430||frame==490)raw_now=PSP_CTRL_SQUARE;
  if(frame==500)raw_now=PSP_CTRL_SELECT;
#endif
  unsigned edge=raw_now&~old;old=raw_now;xnow=pad.Lx;ynow=pad.Ly;
  seen|=raw_now&ALL_BUTTONS;sys_seen|=raw_now&ALL_SYSTEM;
  if(xnow<xmin)xmin=xnow;
  if(xnow>xmax)xmax=xnow;
  if(ynow<ymin)ymin=ynow;
  if(ynow>ymax)ymax=ynow;
  uint64_t now=sceKernelGetSystemTimeWide();int do_save=0;
  if(!page){
   if((raw_now&SAVE_KEYS)==SAVE_KEYS){if(!held)held=now;if(now-held>=1200000)save_armed=1;}
   else {if(save_armed&&!(raw_now&SAVE_KEYS))do_save=1;if(!(raw_now&SAVE_KEYS)){held=0;save_armed=0;}else if(!save_armed)held=0;}
   if((raw_now&MANUAL_KEYS)==MANUAL_KEYS){if(!manual_held)manual_held=now;if(now-manual_held>=1200000)page_armed=1;}
   else if(!(raw_now&MANUAL_KEYS)){if(page_armed){page=1;pspDebugScreenClear();}page_armed=0;manual_held=0;}
   else if(!page_armed)manual_held=0;
  }else{
   if(edge&PSP_CTRL_LEFT)selected=(selected+3)%4;
   if(edge&PSP_CTRL_RIGHT)selected=(selected+1)%4;
   if(edge&PSP_CTRL_CIRCLE)manual[selected]=1;
   if(edge&PSP_CTRL_CROSS)manual[selected]=2;
   if(edge&PSP_CTRL_TRIANGLE)manual[selected]=0;
   if(edge&PSP_CTRL_SQUARE){if(tone_channel>=0)tone_stop();else tone_start();}
   if(edge&PSP_CTRL_SELECT){tone_stop();page=0;pspDebugScreenClear();}
   if(tone_channel>=0)sceAudioOutput(tone_channel,0x3000,tone);
  }
  if(page)manual_screen();else{main_screen();if(save_armed)line(32,GREEN,"Release START + SELECT to save");}
  if(do_save&&!page){save_result();line(32,AQUA,save_status);}
  frame++;
 }
 tone_stop();sceKernelExitGame();return 0;
}
