#include <pspuser.h>
#include <pspgu.h>
#include <pspgum.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspkernel.h>

PSP_MODULE_INFO("Road Dash", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define W 480
#define H 272
#define ROAD_X 80
#define ROAD_W 320
#define LANE_W (ROAD_W / 3)

static unsigned int __attribute__((aligned(16))) list[262144];

typedef struct {
    unsigned int color;
    float x, y, z;
} Vertex;

static const unsigned char digits[10][5] = {
    {7,5,5,5,7}, {2,6,2,2,7}, {7,1,7,4,7}, {7,1,7,1,7},
    {5,5,7,1,1}, {7,4,7,1,7}, {7,4,7,5,7}, {7,1,1,1,1},
    {7,5,7,5,7}, {7,5,7,1,7}
};

static int exit_callback(int a, int b, void *c) {
    (void)a; (void)b; (void)c;
    sceKernelExitGame();
    return 0;
}

static int callback_thread(SceSize args, void *argp) {
    (void)args; (void)argp;
    int cb = sceKernelCreateCallback("Exit Callback", exit_callback, 0);
    if (cb >= 0) sceKernelRegisterExitCallback(cb);
    sceKernelSleepThreadCB();
    return 0;
}

static void setup_callbacks(void) {
    int th = sceKernelCreateThread("callback_thread", callback_thread,
                                   0x11, 0xFA0, 0, 0);
    if (th >= 0) sceKernelStartThread(th, 0, 0);
}

static void rect(float x, float y, float w, float h, unsigned int color) {
    Vertex *v = (Vertex *)sceGuGetMemory(sizeof(Vertex) * 4);
    v[0] = (Vertex){color, x,     y,     0};
    v[1] = (Vertex){color, x + w, y,     0};
    v[2] = (Vertex){color, x,     y + h, 0};
    v[3] = (Vertex){color, x + w, y + h, 0};
    sceGuDrawArray(GU_TRIANGLE_STRIP,
        GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, 4, 0, v);
}

static void digit(int n, int x, int y) {
    int row, col;
    if (n < 0 || n > 9) return;
    for (row = 0; row < 5; row++)
        for (col = 0; col < 3; col++)
            if (digits[n][row] & (1 << (2 - col)))
                rect((float)(x + col * 5), (float)(y + row * 5),
                     4, 4, 0xffffffff);
}

static void draw_score(int score) {
    int d[6], count = 0, i;
    if (score == 0) d[count++] = 0;
    while (score > 0 && count < 6) {
        d[count++] = score % 10;
        score /= 10;
    }
    for (i = count - 1; i >= 0; i--)
        digit(d[i], 18 + (count - 1 - i) * 20, 18);
}

static void draw_car(int lane, int y, unsigned int body) {
    int x = ROAD_X + lane * LANE_W + 31;
    rect((float)x, (float)(y + 5), 46, 58, 0xff101010);
    rect((float)(x + 5), (float)y, 36, 62, body);
    rect((float)(x + 10), (float)(y + 9), 26, 17, 0xffbdeeff);
    rect((float)(x + 10), (float)(y + 34), 26, 14, 0xff202c38);
    rect((float)(x + 8), (float)(y + 2), 8, 5, 0xffffffff);
    rect((float)(x + 28), (float)(y + 2), 8, 5, 0xffffffff);
}

static void draw_scene(int lane, int obstacle_y, int obstacle_lane,
                       int score, int game_over, int dash) {
    int i;
    sceGuStart(GU_DIRECT, list);
    sceGuClearColor(0xff182b19);
    sceGuClear(GU_COLOR_BUFFER_BIT);

    rect(ROAD_X - 12, 0, ROAD_W + 24, H, 0xff34383d);
    rect(ROAD_X, 0, 4, H, 0xffeeeeee);
    rect(ROAD_X + ROAD_W - 4, 0, 4, H, 0xffeeeeee);

    for (i = 1; i <= 2; i++) {
        int y;
        for (y = -30 + dash; y < H; y += 58)
            rect((float)(ROAD_X + i * LANE_W - 2), (float)y,
                 4, 30, 0xffd9d9d9);
    }

    draw_score(score);
    draw_car(obstacle_lane, obstacle_y, 0xff2878d0);
    if (!game_over)
        draw_car(lane, 202, 0xff28b9e8);
    else {
        rect(110, 115, 260, 42, 0xff9b2525);
        rect(125, 127, 230, 5, 0xffffffff);
        rect(125, 140, 180, 5, 0xffffffff);
    }

    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuSwapBuffers();
}

int main(void) {
    SceCtrlData pad;
    int lane = 1, obstacle_lane = 0, obstacle_y = -70;
    int score = 0, game_over = 0, dash = 0;
    unsigned int old_buttons = 0;

    setup_callbacks();
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_DIGITAL);

    sceGuInit();
    sceGuStart(GU_DIRECT, list);
    sceGuDrawBuffer(GU_PSM_8888, (void *)0, 512);
    sceGuDispBuffer(W, H, (void *)0x88000, 512);
    sceGuOffset(2048 - (W / 2), 2048 - (H / 2));
    sceGuViewport(2048, 2048, W, H);
    sceGuScissor(0, 0, W, H);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuDisable(GU_DEPTH_TEST);
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);

    for (;;) {
        unsigned int pressed;
        sceCtrlReadBufferPositive(&pad, 1);
        pressed = pad.Buttons & ~old_buttons;
        old_buttons = pad.Buttons;

        if (pressed & PSP_CTRL_START) break;

        if (game_over) {
            if (pressed & PSP_CTRL_CROSS) {
                lane = 1; obstacle_lane = 0; obstacle_y = -70;
                score = 0; game_over = 0; dash = 0;
            }
        } else {
            if ((pressed & PSP_CTRL_LEFT) && lane > 0) lane--;
            if ((pressed & PSP_CTRL_RIGHT) && lane < 2) lane++;

            obstacle_y += 3;
            dash = (dash + 3) % 58;
            if (obstacle_y > H) {
                obstacle_y = -65;
                obstacle_lane = (score * 7 + 1) % 3;
                score++;
            }
            if (obstacle_y > 145 && obstacle_y < 255 &&
                obstacle_lane == lane)
                game_over = 1;
        }

        draw_scene(lane, obstacle_y, obstacle_lane, score, game_over, dash);
    }

    sceGuDisplay(GU_FALSE);
    sceGuTerm();
    sceKernelExitGame();
    return 0;
}
