#include <pspuser.h>
#include <pspgu.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspkernel.h>
#include <wchar.h>

PSP_MODULE_INFO("MOTO DASH", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);
#define W 480
#define H 272
#define RX 104
#define RW 272
#define LW (RW / 3)
#define NR 3

static unsigned int __attribute__((aligned(16))) list[262144];
typedef struct { unsigned int color; float x,y,z; } Vertex;
typedef struct { int lane,y; unsigned int color; } Rival;
static Rival rivals[NR];
static int lane=1, score=0, speed=3, scroll=0, state=0;
static unsigned int old_buttons=0;

static int exit_cb(int a,int b,void*c){(void)a;(void)b;(void)c;sceKernelExitGame();return 0;}
static int cb_thread(SceSize a,void*b){(void)a;(void)b;int cb=sceKernelCreateCallback("Exit Callback",exit_cb,0);if(cb>=0)sceKernelRegisterExitCallback(cb);sceKernelSleepThreadCB();return 0;}
static void setup_cb(void){int t=sceKernelCreateThread("callback_thread",cb_thread,0x11,0xFA0,0,0);if(t>=0)sceKernelStartThread(t,0,0);}

static void rect(float x,float y,float w,float h,unsigned int c){
 Vertex*v=(Vertex*)sceGuGetMemory(sizeof(Vertex)*4);
 v[0]=(Vertex){c,x,y,0};v[1]=(Vertex){c,x+w,y,0};v[2]=(Vertex){c,x,y+h,0};v[3]=(Vertex){c,x+w,y+h,0};
 sceGuDrawArray(GU_TRIANGLE_STRIP,GU_COLOR_8888|GU_VERTEX_32BITF|GU_TRANSFORM_2D,4,0,v);
}
static void glyph(wchar_t c,unsigned char*p){
 int i;for(i=0;i<7;i++)p[i]=0;
 switch(c){
 case L'А':case L'A':p[0]=14;p[1]=17;p[2]=17;p[3]=31;p[4]=17;p[5]=17;p[6]=17;break;
 case L'Б':p[0]=31;p[1]=16;p[2]=16;p[3]=30;p[4]=17;p[5]=17;p[6]=30;break;
 case L'В':case L'B':p[0]=30;p[1]=17;p[2]=17;p[3]=30;p[4]=17;p[5]=17;p[6]=30;break;
 case L'Г':p[0]=31;p[1]=16;p[2]=16;p[3]=16;p[4]=16;p[5]=16;p[6]=16;break;
 case L'Д':p[0]=14;p[1]=17;p[2]=17;p[3]=17;p[4]=17;p[5]=31;p[6]=17;break;
 case L'Е':case L'Ё':case L'E':p[0]=31;p[1]=16;p[2]=16;p[3]=30;p[4]=16;p[5]=16;p[6]=31;break;
 case L'Ж':p[0]=21;p[1]=21;p[2]=14;p[3]=31;p[4]=14;p[5]=21;p[6]=21;break;
 case L'З':p[0]=30;p[1]=1;p[2]=1;p[3]=14;p[4]=1;p[5]=1;p[6]=30;break;
 case L'И':p[0]=17;p[1]=19;p[2]=21;p[3]=25;p[4]=17;p[5]=17;p[6]=17;break;
 case L'Й':p[0]=10;p[1]=4;p[2]=17;p[3]=19;p[4]=21;p[5]=25;p[6]=17;break;
 case L'К':case L'K':p[0]=17;p[1]=18;p[2]=20;p[3]=24;p[4]=20;p[5]=18;p[6]=17;break;
 case L'Л':p[0]=7;p[1]=9;p[2]=17;p[3]=17;p[4]=17;p[5]=17;p[6]=17;break;
 case L'М':case L'M':p[0]=17;p[1]=27;p[2]=21;p[3]=21;p[4]=17;p[5]=17;p[6]=17;break;
 case L'Н':case L'H':p[0]=17;p[1]=17;p[2]=31;p[3]=17;p[4]=17;p[5]=17;p[6]=17;break;
 case L'О':case L'O':p[0]=14;p[1]=17;p[2]=17;p[3]=17;p[4]=17;p[5]=17;p[6]=14;break;
 case L'П':p[0]=31;p[1]=17;p[2]=17;p[3]=17;p[4]=17;p[5]=17;p[6]=17;break;
 case L'Р':case L'P':p[0]=30;p[1]=17;p[2]=17;p[3]=30;p[4]=16;p[5]=16;p[6]=16;break;
 case L'С':case L'C':p[0]=15;p[1]=16;p[2]=16;p[3]=16;p[4]=16;p[5]=16;p[6]=15;break;
 case L'Т':case L'T':p[0]=31;p[1]=4;p[2]=4;p[3]=4;p[4]=4;p[5]=4;p[6]=4;break;
 case L'У':case L'Y':p[0]=17;p[1]=17;p[2]=17;p[3]=15;p[4]=1;p[5]=17;p[6]=14;break;
 case L'Ф':p[0]=4;p[1]=14;p[2]=21;p[3]=21;p[4]=14;p[5]=4;p[6]=4;break;
 case L'Х':case L'X':p[0]=17;p[1]=17;p[2]=10;p[3]=4;p[4]=10;p[5]=17;p[6]=17;break;
 case L'Ч':p[0]=17;p[1]=17;p[2]=17;p[3]=15;p[4]=1;p[5]=1;p[6]=1;break;
 case L'Ш':p[0]=21;p[1]=21;p[2]=21;p[3]=21;p[4]=21;p[5]=21;p[6]=31;break;
 case L'Щ':p[0]=21;p[1]=21;p[2]=21;p[3]=21;p[4]=21;p[5]=31;p[6]=1;break;
 case L'Ы':p[0]=17;p[1]=17;p[2]=29;p[3]=21;p[4]=21;p[5]=29;p[6]=17;break;
 case L'Ь':p[0]=16;p[1]=16;p[2]=30;p[3]=17;p[4]=17;p[5]=17;p[6]=30;break;
 case L'Я':p[0]=15;p[1]=17;p[2]=17;p[3]=15;p[4]=5;p[5]=9;p[6]=17;break;
 case L'D':p[0]=30;p[1]=17;p[2]=17;p[3]=17;p[4]=17;p[5]=17;p[6]=30;break;
 case L'S':p[0]=15;p[1]=16;p[2]=16;p[3]=14;p[4]=1;p[5]=1;p[6]=30;break;
 case L' ':break;case L':':p[2]=4;p[5]=4;break;case L'-':p[3]=31;break;case L'!':p[0]=4;p[1]=4;p[2]=4;p[3]=4;p[4]=4;p[6]=4;break;
 }
}
static void text(const wchar_t*s,int x,int y,int z,unsigned int c){
 int r,k;unsigned char p[7];while(*s){glyph(*s++,p);for(r=0;r<7;r++)for(k=0;k<5;k++)if(p[r]&(1<<(4-k)))rect((float)(x+k*z),(float)(y+r*z),(float)z,(float)z,c);x+=6*z;}
}
static const unsigned char nums[10][5]={{7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},{5,5,7,1,1},{7,4,7,1,7},{7,4,7,5,7},{7,1,1,1,1},{7,5,7,5,7},{7,5,7,1,7}};
static void number(int n,int x,int y){int d[6],c=0,i,r,k;if(!n)d[c++]=0;while(n>0&&c<6){d[c++]=n%10;n/=10;}for(i=c-1;i>=0;i--)for(r=0;r<5;r++)for(k=0;k<3;k++)if(nums[d[i]][r]&(1<<(2-k)))rect((float)(x+(c-1-i)*20+k*5),(float)(y+r*5),4,4,0xffffdf54);}
static void bike(int l,int y,unsigned int col){
 int x=RX+l*LW+LW/2;
 rect((float)(x-7), (float)(y-28),14,17,0xff111111);
 rect((float)(x-7), (float)(y+13),14,17,0xff111111);
 rect((float)(x-5), (float)(y-20),10,38,col);
 rect((float)(x-11),(float)(y-8),22,14,col);
 rect((float)(x-5),(float)(y-13),10,8,0xffe6f4ff);
 rect((float)(x-4),(float)(y-2),8,9,0xffd8a477);
 rect((float)(x-4),(float)(y-27),8,4,0xffffff66);
 rect((float)(x-4),(float)(y+26),8,4,0xffff4444);
}
static void reset_game(void){int i;lane=1;score=0;speed=3;scroll=0;state=1;for(i=0;i<NR;i++){rivals[i].lane=(i+1)%3;rivals[i].y=-80-i*115;rivals[i].color=(i==0)?0xffd94a35:(i==1)?0xffe0b52c:0xff42a86b;}}
static void road(void){
 int y,i;rect(0,0,RX-12,H,0xff276b32);rect(RX+RW+12,0,W-RX-RW-12,H,0xff276b32);
 rect(RX-12,0,RW+24,H,0xff33383d);rect(RX,0,RW,H,0xff555a60);
 rect(RX-8,0,5,H,0xffeeeeee);rect(RX+RW+3,0,5,H,0xffeeeeee);
 for(i=1;i<3;i++)for(y=-36+scroll;y<H;y+=58)rect((float)(RX+i*LW-2),(float)y,4,29,0xffdedede);
 for(y=-20+scroll*2;y<H;y+=70){rect(24,(float)y,30,7,0xff398b43);rect(420,(float)(y+24),34,7,0xff398b43);}
}
static void menu(void){
 rect(0,0,W,H,0xff142b3a);rect(0,185,W,87,0xff276b32);
 rect(60,35,360,132,0xff33383d);rect(68,43,344,116,0xff555a60);
 text(L"MOTO DASH",119,62,4,0xffffd84a);
 text(L"НАЖМИ X ДЛЯ СТАРТА",102,124,2,0xffffffff);
 text(L"ВЛЕВО ВПРАВО",180,157,1,0xffeeeeee);text(L"СТАРТ",210,204,2,0xffffffff);text(L"ВЫХОД: START",180,239,1,0xffeeeeee);
 bike(1,181,0xff28b9e8);
}
static void render(void){
 int i;sceGuStart(GU_DIRECT,list);sceGuClearColor(0xff142b3a);sceGuClear(GU_COLOR_BUFFER_BIT);
 road();for(i=0;i<NR;i++)bike(rivals[i].lane,rivals[i].y,rivals[i].color);bike(lane,220,0xff28b9e8);
 rect(0,0,W,25,0xdd101820);text(L"ОЧКИ",10,7,1,0xffffffff);number(score,62,7);
 text(L"СКОРОСТЬ",350,7,1,0xffffffff);number(speed*20,430,7);
 if(state==2){rect(75,96,330,84,0xee101820);text(L"СТОЛКНОВЕНИЕ",112,111,2,0xffff6655);text(L"X - ПОВТОР",156,145,2,0xffffffff);}
 if(state==3){rect(75,96,330,84,0xee101820);text(L"ФИНИШ!",181,110,3,0xffffdf54);text(L"X - ЕЩЁ РАЗ",151,148,2,0xffffffff);}
 sceGuFinish();sceGuSync(0,0);sceDisplayWaitVblankStart();sceGuSwapBuffers();
}
static void update(void){
 int i;scroll=(scroll+speed)%58;if(speed<7&&score>=speed*100)speed++;
 for(i=0;i<NR;i++){rivals[i].y+=speed;if(rivals[i].y>300){rivals[i].y=-35-(score%3)*55;rivals[i].lane=(rivals[i].lane+1+(score%2))%3;score+=10;if(score>=500)state=3;}
 if(rivals[i].y>185&&rivals[i].y<250&&rivals[i].lane==lane)state=2;}
}
int main(void){
 SceCtrlData pad;setup_cb();sceCtrlSetSamplingCycle(0);sceCtrlSetSamplingMode(PSP_CTRL_MODE_DIGITAL);
 sceGuInit();sceGuStart(GU_DIRECT,list);sceGuDrawBuffer(GU_PSM_8888,(void*)0,512);sceGuDispBuffer(W,H,(void*)0x88000,512);
 sceGuOffset(2048-W/2,2048-H/2);sceGuViewport(2048,2048,W,H);sceGuScissor(0,0,W,H);sceGuEnable(GU_SCISSOR_TEST);sceGuDisable(GU_DEPTH_TEST);
 sceGuFinish();sceGuSync(0,0);sceDisplayWaitVblankStart();sceGuDisplay(GU_TRUE);
 for(;;){unsigned int pressed;sceCtrlReadBufferPositive(&pad,1);pressed=pad.Buttons&~old_buttons;old_buttons=pad.Buttons;
 if(pressed&PSP_CTRL_START){if(state==0)break;state=0;}
 if(state==0){if(pressed&PSP_CTRL_CROSS)reset_game();sceGuStart(GU_DIRECT,list);sceGuClearColor(0xff142b3a);sceGuClear(GU_COLOR_BUFFER_BIT);menu();sceGuFinish();sceGuSync(0,0);sceDisplayWaitVblankStart();sceGuSwapBuffers();}
 else{if(state==1){if((pressed&PSP_CTRL_LEFT)&&lane>0)lane--;if((pressed&PSP_CTRL_RIGHT)&&lane<2)lane++;if(pressed&PSP_CTRL_CROSS)speed=7;update();}else if(pressed&PSP_CTRL_CROSS)reset_game();render();}
 }
 sceGuDisplay(GU_FALSE);sceGuTerm();sceKernelExitGame();return 0;
}
