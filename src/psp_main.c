#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include "battle_sim.h"
#include "game_meta.h"

PSP_MODULE_INFO(GAME_TITLE_SHORT, 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

static int exit_callback(int arg1, int arg2, void *common) {
    (void)arg1; (void)arg2; (void)common;
    sceKernelExitGame();
    return 0;
}

static int callback_thread(SceSize args, void *argp) {
    (void)args; (void)argp;
    int cbid = sceKernelCreateCallback("ExitCallback", exit_callback, NULL);
    sceKernelRegisterExitCallback(cbid);
    sceKernelSleepThreadCB();
    return 0;
}

int main(void) {
    SceCtrlData pad;
    BattleSim sim;
    u32 prev = 0;

    int thid = sceKernelCreateThread("cb", callback_thread, 0x11, 0xFA0, 0, 0);
    if (thid >= 0) sceKernelStartThread(thid, 0, 0);

    pspDebugScreenInit();
    sim_init(&sim);
    sim_lock_nearest(&sim);

    while (1) {
        sceCtrlPeekBufferPositive(&pad, 1);
        u32 pressed = pad.Buttons & ~prev;
        prev = pad.Buttons;

        if (pressed & PSP_CTRL_SELECT)   sim_toggle_pause(&sim);
        if (pressed & PSP_CTRL_CROSS)    sim_basic_slash(&sim);
        if (pressed & PSP_CTRL_TRIANGLE) sim_cast_locked_element(&sim, ELEM_FIRE, 15);
        if (pressed & PSP_CTRL_SQUARE)   sim_use_item(&sim, 0, 2);
        if (pressed & PSP_CTRL_CIRCLE)   sim_swap_member(&sim, 2, 3);
        if (pressed & PSP_CTRL_RTRIGGER) sim_lock_nearest(&sim);

        sim_tick_realtime(&sim, 1.0f / 60.0f);

        pspDebugScreenSetXY(0, 0);
        pspDebugScreenClear();
        pspDebugScreenPrintf("%s (%s)\n", GAME_TITLE, GAME_VERSION_STR);
        pspDebugScreenPrintf("Mode: %s | Blade: %s | MC MP: %d\n",
            sim.mode == BATTLE_TACTICAL_PAUSE ? "PAUSE" : "REALTIME",
            elem_name(sim.blade_elem),
            sim.roster[0].mp);
        pspDebugScreenPrintf("Target: %s (%d/%d)\n",
            sim.locked_enemy_id >= 0 ? sim.enemies[sim.locked_enemy_id].name : "NONE",
            sim.locked_enemy_id >= 0 ? sim.enemies[sim.locked_enemy_id].hp : 0,
            sim.locked_enemy_id >= 0 ? sim.enemies[sim.locked_enemy_id].max_hp : 0);
        pspDebugScreenPrintf("\n[SELECT] Pause  [X] Slash  [/\\] Fire Lock\n");
        pspDebugScreenPrintf("[[]] Potion->Putri  [O] Swap  [R] Lock\n");

        sceDisplayWaitVblankStart();
    }
    return 0;
}
