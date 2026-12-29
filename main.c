#include <pspkernel.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <pspdebug.h>
#include <stdio.h>
#include <stdint.h>

PSP_MODULE_INFO("PSP Button Checker", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

#define BG 0xff18120d
#define WHITE 0xffeee9dc
#define MUTED 0xff8d8278
#define AQUA 0xffffd78b
#define GREEN 0xff70ed79
#define AMBER 0xff58c6ff
#define ALL_BUTTONS (PSP_CTRL_UP|PSP_CTRL_DOWN|PSP_CTRL_LEFT|PSP_CTRL_RIGHT|PSP_CTRL_LTRIGGER|PSP_CTRL_RTRIGGER|PSP_CTRL_TRIANGLE|PSP_CTRL_CIRCLE|PSP_CTRL_CROSS|PSP_CTRL_SQUARE|PSP_CTRL_SELECT|PSP_CTRL_START)

typedef struct {
  unsigned mask;
  const char *name;
  int x, y;
} Button;
static const Button buttons[] = {
 {PSP_CTRL_LTRIGGER, "L", 4, 5}, {PSP_CTRL_RTRIGGER, "R", 54, 5},
 {PSP_CTRL_UP, "UP", 12, 8}, {PSP_CTRL_LEFT, "LEFT", 1, 11},
 {PSP_CTRL_RIGHT, "RIGHT", 23, 11}, {PSP_CTRL_DOWN, "DOWN", 12, 14},
 {PSP_CTRL_TRIANGLE, "TRIANGLE", 49, 8}, {PSP_CTRL_SQUARE, "SQUARE", 38, 11},
 {PSP_CTRL_CIRCLE, "CIRCLE", 56, 11}, {PSP_CTRL_CROSS, "CROSS", 49, 14},
 {PSP_CTRL_SELECT, "SELECT", 22, 17}, {PSP_CTRL_START, "START", 36, 17}
};
static int exit_callback(int a, int b, void *common) {
 (void)a; (void)b; (void)common;
 sceKernelExitGame();
 return 0;
}
static int callback_thread(SceSize args, void *argp) {
 (void)args; (void)argp;
 int cb = sceKernelCreateCallback("Home exit", exit_callback, NULL);
 if(cb >= 0) sceKernelRegisterExitCallback(cb);
 sceKernelSleepThreadCB();
 return 0;
}
static void setup_callbacks(void) {
 int th = sceKernelCreateThread("Home callback", callback_thread, 0x11, 0xFA0, 0, 0);
 if(th >= 0) sceKernelStartThread(th, 0, NULL);
}
static void at(int x, int y, unsigned color, const char *s) {
 pspDebugScreenSetXY(x,y);
 pspDebugScreenSetTextColor(color);
 pspDebugScreenPrintf("%s",s);
}
static int count_bits(unsigned u) {
 int n=0; while(u) { u &= u-1; ++n; } return n;
}
static void draw_button(const Button *b, unsigned now, unsigned seen) {
 char label[20];
 unsigned color = (now & b->mask) ? GREEN : ((seen & b->mask) ? AMBER : MUTED);
 const char mark = (now & b->mask) ? '*' : ((seen & b->mask) ? '+' : ' ');
 snprintf(label,sizeof(label),"[%c%-8s]",mark,b->name);
 at(b->x,b->y,color,label);
}
static void draw_grid(unsigned x, unsigned y) {
 enum { W=19, H=9 };
 int px=(int)(x*(W-1)+127)/255, py=(int)(y*(H-1)+127)/255;
 for(int row=0;row<H;row++) {
  char line[W+3];
  line[0]='|'; line[W+1]='|'; line[W+2]='\0';
  for(int col=0;col<W;col++) {
   line[col+1]=(col==px && row==py)?'@':(col==W/2 && row==H/2)?'+':'.';
  }
  at(3,22+row,WHITE,line);
 }
}
int main(void) {
 setup_callbacks();
 pspDebugScreenInit();
 pspDebugScreenSetBackColor(BG);
 pspDebugScreenSetTextColor(WHITE);
 pspDebugScreenClear();
 pspDebugScreenEnableBackColor(1);
 pspDebugScreenClearLineDisable();
 sceCtrlSetSamplingCycle(0);
 sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
 at(2,0,AQUA,"PSP BUTTON CHECKER  v1.0");
 at(2,2,WHITE,"*=pressed (green)   +=tested (amber)   blank=untested");
 at(24,5,AQUA,"DIGITAL BUTTONS");
 at(2,20,AQUA,"ANALOG STICK");
 at(28,22,WHITE,"Raw position (0..255)");
 at(28,26,WHITE,"Min / Max since start");
 at(2,32,MUTED,"HOME : System exit menu    START / SELECT : test only");
 unsigned seen=0; int xmin=255,xmax=0,ymin=255,ymax=0;
 SceCtrlData pad={0};
 while(1) {
  sceDisplayWaitVblankStart();
  if(sceCtrlPeekBufferPositive(&pad,1)<=0) continue;
  unsigned now=pad.Buttons;
  int x=pad.Lx,y=pad.Ly;
  seen |= now & ALL_BUTTONS;
  if(x<xmin) xmin=x;
  if(x>xmax) xmax=x;
  if(y<ymin) ymin=y;
  if(y>ymax) ymax=y;
  for(unsigned i=0;i<sizeof(buttons)/sizeof(buttons[0]);i++)
   draw_button(&buttons[i],now,seen);
  char buf[52];
  snprintf(buf,sizeof(buf),"TESTED %02d/12  %s",count_bits(seen),((seen&ALL_BUTTONS)==ALL_BUTTONS)?"ALL OK":"      ");
  at(42,0,((seen&ALL_BUTTONS)==ALL_BUTTONS)?GREEN:WHITE,buf);
  draw_grid(x,y);
  snprintf(buf,sizeof(buf),"X %3d   Y %3d  (center ~128)",x,y);
  at(28,23,GREEN,buf);
  snprintf(buf,sizeof(buf),"X %3d / %3d    Y %3d / %3d",xmin,xmax,ymin,ymax);
  at(28,27,WHITE,buf);
  snprintf(buf,sizeof(buf),"Button mask: %08X",now);
  at(28,29,MUTED,buf);
 }
 return 0;
}
