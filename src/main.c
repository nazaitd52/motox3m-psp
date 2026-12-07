#include <pspuser.h>
#include <pspdebug.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspkernel.h>
#include <string.h>

PSP_MODULE_INFO("Road Dash", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

static int exit_callback(int arg1, int arg2, void *common) {
    (void)arg1; (void)arg2; (void)common;
    sceKernelExitGame();
    return 0;
}

static int callback_thread(SceSize args, void *argp) {
    (void)args; (void)argp;
    int cbid = sceKernelCreateCallback("Exit Callback", exit_callback, NULL);
    if (cbid >= 0) sceKernelRegisterExitCallback(cbid);
    sceKernelSleepThreadCB();
    return 0;
}

static void setup_callbacks(void) {
    int thid = sceKernelCreateThread("callback_thread", callback_thread,
                                     0x11, 0xFA0, 0, 0);
    if (thid >= 0) sceKernelStartThread(thid, 0, 0);
}

static void reset_game(int *lane, int *obstacle_lane, int *obstacle_y,
                       int *score, int *tick, int *game_over) {
    *lane = 1;
    *obstacle_lane = 0;
    *obstacle_y = 0;
    *score = 0;
    *tick = 0;
    *game_over = 0;
}

int main(void) {
    SceCtrlData pad;
    int lane, obstacle_lane, obstacle_y, score, tick, game_over;
    char road[40];

    setup_callbacks();
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_DIGITAL);
    pspDebugScreenInit();
    reset_game(&lane, &obstacle_lane, &obstacle_y, &score, &tick, &game_over);

    for (;;) {
        sceCtrlReadBufferPositive(&pad, 1);
        if (pad.Buttons & PSP_CTRL_START) break;

        if (game_over) {
            if (pad.Buttons & PSP_CTRL_CROSS) {
                reset_game(&lane, &obstacle_lane, &obstacle_y,
                           &score, &tick, &game_over);
            }
        } else {
            if ((pad.Buttons & PSP_CTRL_LEFT) && lane > 0) lane--;
            if ((pad.Buttons & PSP_CTRL_RIGHT) && lane < 2) lane++;

            tick++;
            if (tick >= 8) {
                tick = 0;
                obstacle_y++;
                if (obstacle_y > 10) {
                    obstacle_y = 0;
                    obstacle_lane = (score * 7 + 1) % 3;
                    score++;
                }
                if (obstacle_y == 9 && lane == obstacle_lane)
                    game_over = 1;
            }
        }

        pspDebugScreenClear();
        pspDebugScreenSetXY(0, 0);
        pspDebugScreenPrintf("ROAD DASH  |  SCORE: %d", score);
        pspDebugScreenSetXY(0, 1);
        pspDebugScreenPrintf("LEFT/RIGHT: CHANGE LANE   START: EXIT");

        for (int row = 0; row < 12; row++) {
            memset(road, ' ', sizeof(road));
            road[0] = '|'; road[8] = '|'; road[16] = '|';
            road[24] = '|'; road[32] = '|';
            road[33] = '\0';

            if (!game_over && row == obstacle_y + 2)
                road[4 + obstacle_lane * 8] = 'X';
            if (row == 11)
                road[4 + lane * 8] = 'A';

            pspDebugScreenSetXY(0, row + 3);
            pspDebugScreenPrintf("%s", road);
        }

        pspDebugScreenSetXY(0, 17);
        if (game_over)
            pspDebugScreenPrintf("CRASH! PRESS X TO PLAY AGAIN");
        else
            pspDebugScreenPrintf("A = YOUR CAR   X = ROAD BLOCK");

        sceDisplayWaitVblankStart();
    }

    sceKernelExitGame();
    return 0;
}
