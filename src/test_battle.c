#include "battle_sim.h"
#include "game_meta.h"
#include <stdio.h>

int main(void) {
    BattleSim sim;
    sim_init(&sim);

    printf("=== %s (%s) ===\n", GAME_TITLE, GAME_VERSION_STR);
    printf("=== TEST 1: REALTIME + LOCK + SLASH ===\n");
    sim_lock_nearest(&sim);
    sim_basic_slash(&sim);
    sim_tick_realtime(&sim, 1.0f);

    printf("\n=== TEST 2: TACTICAL PAUSE (FIRE LOCK + POTION + SWAP) ===\n");
    sim_toggle_pause(&sim);
    sim_cast_locked_element(&sim, ELEM_FIRE, 15);
    sim_use_item(&sim, 0, 2);
    sim_swap_member(&sim, 2, 3);
    sim_toggle_pause(&sim);

    printf("\n=== TEST 3: RESUME REALTIME (BURN TICK) ===\n");
    sim_tick_realtime(&sim, 1.0f);
    sim_tick_realtime(&sim, 1.0f);

    printf("\n=== TEST 4: PINDAH TARGET KE SLIME + LIGHT LOCK ===\n");
    sim_lock_nearest(&sim);
    sim_toggle_pause(&sim);
    sim_cast_locked_element(&sim, ELEM_LIGHT, 20);
    sim_toggle_pause(&sim);

    return 0;
}
