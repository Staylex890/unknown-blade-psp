#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include "battle_sim.h"
#include "game_meta.h"
#include "claude_sprite.h"
#include <pspgu.h>
#include <string.h>
#include <stdio.h>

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

static void draw_hp_bar(int hp, int max_hp) {
    if (max_hp <= 0) max_hp = 1;
    if (hp < 0) hp = 0;
    int filled = (hp * 10) / max_hp;
    if (filled > 10) filled = 10;
    pspDebugScreenPrintf("[");
    for (int i = 0; i < 10; i++) {
        pspDebugScreenPrintf(i < filled ? "#" : "-");
    }
    pspDebugScreenPrintf("] %d/%d", hp, max_hp);
}


static unsigned int __attribute__((aligned(16))) gu_list[262144];

typedef struct {
    float u, v;
    unsigned int color;
    float x, y, z;
} SpriteVert;

typedef struct {
    unsigned int color;
    float x, y, z;
} ColorVert;

static void init_gu_2d(void) {
    sceGuInit();
    sceGuStart(GU_DIRECT, gu_list);
    sceGuDrawBuffer(GU_PSM_8888, (void*)0, 512);
    sceGuDispBuffer(480, 272, (void*)0x88000, 512);
    sceGuDepthBuffer((void*)0x110000, 512);
    sceGuOffset(2048 - (480 / 2), 2048 - (272 / 2));
    sceGuViewport(2048, 2048, 480, 272);
    sceGuDepthRange(65535, 0);
    sceGuScissor(0, 0, 480, 272);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuEnable(GU_TEXTURE_2D);
    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
    sceGuTexMode(GU_PSM_8888, 0, 0, 0);
    sceGuTexFunc(GU_TFX_REPLACE, GU_TCC_RGBA);
    sceGuTexFilter(GU_NEAREST, GU_NEAREST);
    sceGuFinish();
    sceGuSync(0, 0);
            anim_tick++;
        if (anim_tick >= 8) {
            anim_tick = 0;
            claude_frame = (claude_frame + 1) % CLAUDE_FRAME_COUNT;
        }
        if (pad.Buttons & PSP_CTRL_LEFT)  { claude_x -= 2.0f; facing_left = 1; }
        if (pad.Buttons & PSP_CTRL_RIGHT) { claude_x += 2.0f; facing_left = 0; }
        if (claude_x < 12.0f)  claude_x = 12.0f;
        if (claude_x > 300.0f) claude_x = 300.0f;
        if (pad.Buttons & PSP_CTRL_TRIANGLE) { lux_timer = 24; lux_x = claude_x + 76.0f; }
        if (lux_timer > 0) { lux_x += 7.0f; lux_timer--; }
        draw_arena_and_claude(claude_frame, claude_x, claude_y, facing_left, lux_timer > 0, lux_x);
        pspDebugScreenSetXY(0, 0);
        sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
}

static void draw_arena_and_claude(int frame_idx, float claude_x, float claude_y, int facing_left, int lux_active, float lux_x) {
    sceGuStart(GU_DIRECT, gu_list);
    sceGuClearColor(0xff141218);
    sceGuClear(GU_COLOR_BUFFER_BIT);

    // Arena ground strip
    sceGuDisable(GU_TEXTURE_2D);
    ColorVert* ground = (ColorVert*)sceGuGetMemory(2 * sizeof(ColorVert));
    ground[0].color = 0xff284232;
    ground[0].x = 0.0f;   ground[0].y = 196.0f; ground[0].z = 0.0f;
    ground[1].color = 0xff192b20;
    ground[1].x = 480.0f; ground[1].y = 272.0f; ground[1].z = 0.0f;
    sceGuDrawArray(GU_SPRITES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, 2, 0, ground);

    // Enemy placeholder box (right side)
    ColorVert* enemy = (ColorVert*)sceGuGetMemory(2 * sizeof(ColorVert));
    enemy[0].color = 0xff7a2e38;
    enemy[0].x = 340.0f; enemy[0].y = 156.0f; enemy[0].z = 0.0f;
    enemy[1].color = 0xffb84a56;
    enemy[1].x = 388.0f; enemy[1].y = 212.0f; enemy[1].z = 0.0f;
    sceGuDrawArray(GU_SPRITES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, 2, 0, enemy);

    // Lux Crescent projectile
    if (lux_active) {
        ColorVert* slash = (ColorVert*)sceGuGetMemory(2 * sizeof(ColorVert));
        slash[0].color = 0xfff5e68c;
        slash[0].x = lux_x;         slash[0].y = 154.0f; slash[0].z = 0.0f;
        slash[1].color = 0xffe0a838;
        slash[1].x = lux_x + 26.0f; slash[1].y = 204.0f; slash[1].z = 0.0f;
        sceGuDrawArray(GU_SPRITES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, 2, 0, slash);
    }

    // Claude 6-frame sprite
    sceGuEnable(GU_TEXTURE_2D);
    sceGuTexImage(0, CLAUDE_TEX_W, CLAUDE_TEX_H, CLAUDE_TEX_W, claude_walk_tex);
    float u0 = (float)(frame_idx * CLAUDE_FRAME_W);
    float v0 = 0.0f;
    float u1 = u0 + (float)CLAUDE_FRAME_W;
    float v1 = (float)CLAUDE_FRAME_H;
    if (facing_left) {
        float tmp = u0; u0 = u1; u1 = tmp;
    }

    SpriteVert* vtx = (SpriteVert*)sceGuGetMemory(2 * sizeof(SpriteVert));
    vtx[0].u = u0; vtx[0].v = v0; vtx[0].color = 0xffffffff;
    vtx[0].x = claude_x; vtx[0].y = claude_y; vtx[0].z = 0.0f;
    vtx[1].u = u1; vtx[1].v = v1; vtx[1].color = 0xffffffff;
    vtx[1].x = claude_x + (float)(CLAUDE_FRAME_W * 2);
    vtx[1].y = claude_y + (float)(CLAUDE_FRAME_H * 2);
    vtx[1].z = 0.0f;
    sceGuDrawArray(GU_SPRITES, GU_TEXTURE_32BITF | GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, 2, 0, vtx);

    sceGuFinish();
    sceGuSync(0, 0);
    sceGuSwapBuffers();
}

int main(void) {
    SceCtrlData pad;
    BattleSim sim;
    u32 prev = 0;
    int wave_num = 1;
    int wave_cleared = 0;
    float dodge_timer = 0.0f;
    float dodge_cd = 0.0f;
    float action_msg_timer = 0.0f;
    char action_msg[32] = "";
    float mp_regen_acc = 0.0f;

    int thid = sceKernelCreateThread("cb", callback_thread, 0x11, 0xFA0, 0, 0);
    if (thid >= 0) sceKernelStartThread(thid, 0, 0);

    pspDebugScreenInit();
    init_gu_2d();
    int anim_tick = 0;
    int claude_frame = 0;
    float claude_x = 84.0f;
    float claude_y = 104.0f;
    int facing_left = 0;
    int lux_timer = 0;
    float lux_x = 160.0f;
    sim_init(&sim);
    sim_lock_nearest(&sim);

    while (1) {
        sceCtrlPeekBufferPositive(&pad, 1);
        u32 pressed = pad.Buttons & ~prev;
        prev = pad.Buttons;

        if (pressed & PSP_CTRL_SELECT)   sim_toggle_pause(&sim);
        if (pressed & PSP_CTRL_TRIANGLE) {
            int prev_id = sim.locked_enemy_id;
            int next_id = -1;
            for (int i = 1; i <= ENEMY_MAX; i++) {
                int idx = (prev_id >= 0 ? (prev_id + i) : (i - 1)) % ENEMY_MAX;
                if (sim.enemies[idx].active && sim.enemies[idx].hp > 0) {
                    next_id = idx;
                    break;
                }
            }
            if (next_id >= 0) {
                sim.locked_enemy_id = next_id;
            } else {
                sim_lock_nearest(&sim);
            }
        }
        if (pressed & PSP_CTRL_SQUARE)   sim_basic_slash(&sim);
    static int menu_open = 0;
    static int menu_char = 0; /* 0 = Claude, 1 = Rena */
    static int menu_sel = 0;  /* 0: Skill, 1: Inventory, 2: Tactic, 3: Cancel */
    static int lead_idx = 0;
        static int potion_count = 3;
    static int pending_skill = 0;
    static int pending_potion = 0;

        if (pressed & PSP_CTRL_CROSS) {
            if (dodge_cd <= 0.0f) {
                dodge_timer = 0.45f;
                dodge_cd = 0.90f;
            }
        }
        if (pressed & PSP_CTRL_CIRCLE) {
            if (!menu_open) {
                menu_open = 1;
                menu_sel = 0;
                snprintf(action_msg, sizeof(action_msg), "PAUSE MENU");
                action_msg_timer = 1.5f;
            } else {
                if (menu_sel == 0) {
                    pending_skill = 1;
                    menu_open = 0;
                } else if (menu_sel == 1) {
                    pending_potion = 1;
                    menu_open = 0;
                } else if (menu_sel == 2) {
                    lead_idx = menu_char;
                    sim_swap_member(&sim, 2, 3);
                    snprintf(action_msg, sizeof(action_msg), "TACTIC LEAD: %s",
                             lead_idx == 0 ? "[Claude]" : " Claude", lead_idx == 1 ? "[Rena]" : " Rena", lead_idx == 0 ? "Claude" : "Rena", menu_open ? "PAUSED" : "LIVE");
                    action_msg_timer = 1.8f;
                    menu_open = 0;
                } else {
                    /* Cancel: tutup menu tanpa antrean */
                    snprintf(action_msg, sizeof(action_msg), "CANCEL");
                    action_msg_timer = 1.0f;
                    menu_open = 0;
                }
            }
        }
        if (menu_open) {
            if (pressed & (PSP_CTRL_LTRIGGER | PSP_CTRL_RTRIGGER)) {
                menu_char = (menu_char + 1) % 2;
                lead_idx = menu_char;
                snprintf(action_msg, sizeof(action_msg), "SELECT: %s",
                         menu_char == 0 ? "Claude" : "Rena");
                action_msg_timer = 2.0f;
            }
            
            if (pressed & (PSP_CTRL_UP | PSP_CTRL_LEFT))  menu_sel = (menu_sel + 3) % 4;
            if (pressed & (PSP_CTRL_DOWN | PSP_CTRL_RIGHT)) menu_sel = (menu_sel + 1) % 4;
        } else {
            if (pressed & PSP_CTRL_LTRIGGER) sim_use_item(&sim, 0, 2);
            if (pressed & PSP_CTRL_RTRIGGER) sim_swap_member(&sim, 2, 3);
        }

        sim_tick_realtime(&sim, 1.0f / 60.0f);
        if (!menu_open && pending_skill) {
            int cost = (lead_idx == 0) ? 15 : 10;
            pending_skill = 0;
            if (sim.roster[0].mp >= cost) {
                sim.roster[0].mp -= cost;
                if (lead_idx == 0) {
                    sim_cast_locked_element(&sim, ELEM_FIRE, cost);
                    snprintf(action_msg, sizeof(action_msg), "LUX CRESCENT! (-%d MP)", cost);
                } else {
                    sim.roster[0].hp += 25;
                    if (sim.roster[0].hp > sim.roster[0].max_hp) {
                        sim.roster[0].hp = sim.roster[0].max_hp;
                    }
                    snprintf(action_msg, sizeof(action_msg), "SOVEREIGN GRACE! +HP (-%d MP)", cost);
                }
            } else {
                snprintf(action_msg, sizeof(action_msg), "MP KURANG! (%d/%d)",
                         sim.roster[0].mp, cost);
            }
            action_msg_timer = 2.0f;
        }
        if (!menu_open && pending_potion) {
            pending_potion = 0;
            if (potion_count > 0) {
                potion_count--;
                sim_use_item(&sim, menu_char, 2);
                sim.roster[0].hp += 30;
                if (sim.roster[0].hp > sim.roster[0].max_hp) {
                    sim.roster[0].hp = sim.roster[0].max_hp;
                }
                snprintf(action_msg, sizeof(action_msg), "POTION (%s)! sisa:%d",
                         menu_char == 0 ? "Claude" : "Rena", potion_count);
            } else {
                snprintf(action_msg, sizeof(action_msg), "POTION HABIS!");
            }
            action_msg_timer = 2.0f;
        }
        if (dodge_timer > 0.0f) {
            dodge_timer -= 1.0f / 60.0f;
            if (dodge_timer < 0.0f) dodge_timer = 0.0f;
        }
        if (dodge_cd > 0.0f) {
            dodge_cd -= 1.0f / 60.0f;
            if (dodge_cd < 0.0f) dodge_cd = 0.0f;
        }
        if (action_msg_timer > 0.0f) {
            action_msg_timer -= 1.0f / 60.0f;
            if (action_msg_timer < 0.0f) action_msg_timer = 0.0f;
        }
        if (!wave_cleared && sim.roster[0].mp < 60) {
            mp_regen_acc += 1.0f / 60.0f;
            if (mp_regen_acc >= 1.5f) {
                mp_regen_acc = 0.0f;
                sim.roster[0].mp += 2;
                if (sim.roster[0].mp > 60) sim.roster[0].mp = 60;
            }
        }
        int burning_count = 0;
        for (int i = 0; i < ENEMY_MAX; i++) {
            if (sim.enemies[i].active && sim.enemies[i].hp > 0 && sim.enemies[i].burn_timer > 0.0f) {
                burning_count++;
            }
        }

        int alive_enemies = 0;
        for (int i = 0; i < ENEMY_MAX; i++) {
            if (sim.enemies[i].active && sim.enemies[i].hp > 0) {
                alive_enemies++;
            }
        }
        wave_cleared = (alive_enemies == 0) ? 1 : 0;
        if (!wave_cleared) {
            int cur = sim.locked_enemy_id;
            int need_switch = (cur < 0 || cur >= ENEMY_MAX ||
                               !sim.enemies[cur].active || sim.enemies[cur].hp <= 0);
            if (need_switch) {
                int next_id = -1;
                for (int i = 1; i <= ENEMY_MAX; i++) {
                    int idx = (cur >= 0 ? (cur + i) : (i - 1)) % ENEMY_MAX;
                    if (sim.enemies[idx].active && sim.enemies[idx].hp > 0) {
                        next_id = idx;
                        break;
                    }
                }
                if (next_id >= 0) {
                    sim.locked_enemy_id = next_id;
                } else {
                    sim_lock_nearest(&sim);
                }
            }
        }
        if (wave_cleared) {
            sim.locked_enemy_id = -1;
        }

        if (wave_cleared && (pressed & PSP_CTRL_START)) {
            wave_num++;
            for (int i = 0; i < ENEMY_MAX; i++) {
                if (sim.enemies[i].active) {
                    sim.enemies[i].max_hp = 80 + (wave_num - 1) * 20;
                    sim.enemies[i].hp = sim.enemies[i].max_hp;
                    sim.enemies[i].burn_timer = 0.0f;
                }
            }
            if (sim.roster[0].mp < 60) {
                sim.roster[0].mp += 20;
                if (sim.roster[0].mp > 60) sim.roster[0].mp = 60;
            }
            sim_lock_nearest(&sim);
            wave_cleared = 0;
        }

        pspDebugScreenSetXY(0, 0);
        pspDebugScreenClear();
        pspDebugScreenPrintf("%s (%s)\n", GAME_TITLE, GAME_VERSION_STR);
        pspDebugScreenPrintf("Mode: %s | Blade: %s | MC MP: %d\n",
            sim.mode == BATTLE_TACTICAL_PAUSE ? "PAUSE" : "REALTIME",
            elem_name(sim.blade_elem),
            sim.roster[0].mp);
        pspDebugScreenPrintf("Wave: %d | Target: %s (%d/%d)\n", wave_num,
            sim.locked_enemy_id >= 0 ? sim.enemies[sim.locked_enemy_id].name : "NONE",
            sim.locked_enemy_id >= 0 ? sim.enemies[sim.locked_enemy_id].hp : 0,
            sim.locked_enemy_id >= 0 ? sim.enemies[sim.locked_enemy_id].max_hp : 0);
        pspDebugScreenPrintf("\n[SELECT] Pause  [/\\] Lock/Next  [[]] Attack\n");
        pspDebugScreenPrintf("[X] Dodge  [O] Menu  [L/R] Char(in menu)\n");
        pspDebugScreenPrintf("Party: %s %s | Lead: %s | %s\n",
                             lead_idx == 0 ? "[Claude]" : " Claude", lead_idx == 1 ? "[Rena]" : " Rena", lead_idx == 0 ? "Claude" : "Rena", menu_open ? "PAUSED" : "LIVE");
        if (menu_open) {
            const char *opts[4] = {"Skill", "Inventory", "Tactic", "Cancel"};
            pspDebugScreenPrintf(">> MENU [%s] : %s  (L/R=Char, D-Pad=Pilih, O=OK)<<\n",
                                 menu_char == 0 ? "Claude" : "Rena", opts[menu_sel]);
        }
        if (action_msg_timer > 0.0f && action_msg[0] != '\0') {
            pspDebugScreenPrintf("Action: %s\n", action_msg);
        }
        if (sim.locked_enemy_id >= 0 && sim.locked_enemy_id < ENEMY_MAX && sim.enemies[sim.locked_enemy_id].active) {
        {
            int c_hp = sim.roster[0].hp;
            int c_max = sim.roster[0].max_hp > 0 ? sim.roster[0].max_hp : 100;
            int r_hp = sim.roster[1].hp;
            int r_max = sim.roster[1].max_hp > 0 ? sim.roster[1].max_hp : 100;
            int c_bars = (c_hp * 8) / c_max;
            int r_bars = (r_hp * 8) / r_max;
            if (c_bars < 0) c_bars = 0; if (c_bars > 8) c_bars = 8;
            if (r_bars < 0) r_bars = 0; if (r_bars > 8) r_bars = 8;
            char c_bar[9], r_bar[9];
            for (int i = 0; i < 8; i++) {
                c_bar[i] = (i < c_bars) ? '#' : '-';
                r_bar[i] = (i < r_bars) ? '#' : '-';
            }
            c_bar[8] = '\0';
            r_bar[8] = '\0';
            pspDebugScreenPrintf("Claude HP:[%s] %d/%d  Rena HP:[%s] %d/%d\n",
                                 c_bar, c_hp, c_max, r_bar, r_hp, r_max);
        }
            pspDebugScreenPrintf("Target HP: ");
            draw_hp_bar(sim.enemies[sim.locked_enemy_id].hp, sim.enemies[sim.locked_enemy_id].max_hp);
            pspDebugScreenPrintf("\n");
        } else {
            pspDebugScreenPrintf("Target HP: [----------] 0/0\n");
        }
        if (dodge_timer > 0.0f) {
            pspDebugScreenPrintf("Status: DODGE! (i-frame)\n");
        } else if (dodge_cd > 0.0f) {
            pspDebugScreenPrintf("Dodge CD: %.1fs\n", dodge_cd);
        }
        if (burning_count > 0) {
            pspDebugScreenPrintf("BURN active on %d enemy\n", burning_count);
        }
        if (wave_cleared) {
            pspDebugScreenPrintf("\n>>> WAVE CLEAR! Tekan [START] Next Wave <<<\n");
        }

        sceDisplayWaitVblankStart();
    }
    return 0;
}
