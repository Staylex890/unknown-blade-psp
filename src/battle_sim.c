#include "battle_sim.h"
#include <stdio.h>

const char *elem_name(ElementType e) {
    switch (e) {
        case ELEM_FIRE:  return "FIRE";
        case ELEM_WATER: return "WATER";
        case ELEM_WIND:  return "WIND";
        case ELEM_EARTH: return "EARTH";
        case ELEM_LIGHT: return "LIGHT";
        case ELEM_DARK:  return "DARK";
        case ELEM_OMNI:  return "OMNI";
        case ELEM_VOID:  return "VOID";
        default:         return "NONE";
    }
}

void sim_init(BattleSim *s) {
    const char *names[ROSTER_MAX] = {
        "MC(Katana)", "Sahabat(Merchant)", "Putri(Light)",
        "Rekan_Fire", "Rekan_Water", "Rekan_Earth"
    };

    s->mode = BATTLE_REALTIME;
    s->atb = 0.0f;
    s->swap_cooldown = 0;
    s->locked_enemy_id = -1;
    s->blade_elem = ELEM_NONE;
    s->ult_void_ready = 0;

    for (int i = 0; i < ROSTER_MAX; i++) {
        s->roster[i].name = names[i];
        s->roster[i].unlocked = (i < 3) ? 1 : 0;
        s->roster[i].is_mc = (i == 0) ? 1 : 0;
        s->roster[i].max_hp = (i == 0) ? 150 : 100;
        s->roster[i].hp = s->roster[i].max_hp;
        s->roster[i].max_mp = (i == 0) ? 60 : 50;
        s->roster[i].mp = s->roster[i].max_mp;
        s->roster[i].in_active = (i < ACTIVE_PARTY_MAX) ? 1 : 0;
    }

    s->active_ids[0] = 0;
    s->active_ids[1] = 1;
    s->active_ids[2] = 2;

    s->roster[2].hp = 10;
    s->roster[3].unlocked = 1;
    s->roster[3].hp = 110;
    s->roster[3].max_hp = 110;

    for (int i = 0; i < ITEM_MAX; i++) {
        s->bag[i].id = ITEM_NONE;
        s->bag[i].name = "-";
        s->bag[i].count = 0;
        s->bag[i].heal_hp = 0;
        s->bag[i].heal_mp = 0;
    }
    s->bag[0] = (BagSlot){ ITEM_POTION, "Potion", 3, 70, 0 };
    s->bag[1] = (BagSlot){ ITEM_ETHER,  "Ether",  2, 0, 30 };

    s->enemies[0] = (EnemyUnit){ "Goblin_Scout", 1, 12.0f, 4.0f, 80,  80,  ELEM_FIRE,  0.0f };
    s->enemies[1] = (EnemyUnit){ "Slime_Core",   1, 18.0f, 7.0f, 110, 110, ELEM_LIGHT, 0.0f };
    s->enemies[2] = (EnemyUnit){ "NONE",         0, 0,     0,    0,   0,   ELEM_NONE,  0.0f };
    s->enemies[3] = (EnemyUnit){ "NONE",         0, 0,     0,    0,   0,   ELEM_NONE,  0.0f };
}

void sim_toggle_pause(BattleSim *s) {
    s->mode = (s->mode == BATTLE_REALTIME) ? BATTLE_TACTICAL_PAUSE : BATTLE_REALTIME;
    printf("[MODE] %s\n", s->mode == BATTLE_TACTICAL_PAUSE ? "TACTICAL_PAUSE (Waktu Berhenti)" : "REALTIME");
}

void sim_tick_realtime(BattleSim *s, float dt) {
    if (s->mode != BATTLE_REALTIME) return;
    s->atb += dt * 25.0f;
    if (s->atb > 100.0f) s->atb = 100.0f;
    if (s->swap_cooldown > 0) s->swap_cooldown--;

    for (int i = 0; i < ENEMY_MAX; i++) {
        EnemyUnit *e = &s->enemies[i];
        if (e->active && e->burn_timer > 0.0f) {
            e->burn_timer -= dt;
            e->hp -= 8;
            if (e->hp < 0) e->hp = 0;
            printf("  [BURN] %s kena 8 dmg (HP: %d/%d)\n", e->name, e->hp, e->max_hp);
            if (e->hp == 0) {
                e->active = 0;
                printf("  [KO] %s tumbang!\n", e->name);
            }
        }
    }
}

int sim_lock_nearest(BattleSim *s) {
    for (int i = 0; i < ENEMY_MAX; i++) {
        if (s->enemies[i].active && s->enemies[i].hp > 0) {
            s->locked_enemy_id = i;
            printf("[LOCK] Target terkunci: %s (Weakness: %s)\n",
                   s->enemies[i].name, elem_name(s->enemies[i].weakness));
            return i;
        }
    }
    s->locked_enemy_id = -1;
    return -1;
}

int sim_basic_slash(BattleSim *s) {
    if (s->mode != BATTLE_REALTIME) return 0;
    if (s->locked_enemy_id < 0 && sim_lock_nearest(s) < 0) return 0;

    EnemyUnit *e = &s->enemies[s->locked_enemy_id];
    int dmg = 18;
    if (e->weakness == s->blade_elem && s->blade_elem != ELEM_NONE) {
        dmg = (int)(dmg * 1.5f);
    }
    e->hp -= dmg;
    if (e->hp < 0) e->hp = 0;
    printf("[SLASH %s] Tebas %s -> %d dmg (HP: %d/%d)\n",
           elem_name(s->blade_elem), e->name, dmg, e->hp, e->max_hp);
    if (e->hp == 0) {
        e->active = 0;
        printf("  [KO] %s tumbang!\n", e->name);
        sim_lock_nearest(s);
    }
    return 1;
}

int sim_cast_locked_element(BattleSim *s, ElementType elem, int mp_cost) {
    PartyMember *mc = &s->roster[0];
    EnemyUnit *e;

    if (s->locked_enemy_id < 0 && sim_lock_nearest(s) < 0) return 0;
    if (mc->mp < mp_cost) {
        printf("[FAIL] MP MC kurang!\n");
        return 0;
    }

    mc->mp -= mp_cost;
    s->blade_elem = elem;
    e = &s->enemies[s->locked_enemy_id];

    int dmg = 34;
    if (e->weakness == elem) {
        dmg = (int)(dmg * 1.5f);
        printf("[WEAKNESS!] ");
    }
    e->hp -= dmg;
    if (e->hp < 0) e->hp = 0;

    if (elem == ELEM_FIRE) {
        e->burn_timer = 2.0f;
    }

    printf("[LOCK-SKILL %s] Katana menyala %s & menyambar %s -> %d dmg (HP: %d/%d, MP MC: %d)\n",
           elem_name(elem), elem_name(elem), e->name, dmg, e->hp, e->max_hp, mc->mp);

    if (e->hp == 0) {
        e->active = 0;
        printf("  [KO] %s tumbang!\n", e->name);
        sim_lock_nearest(s);
    }
    return 1;
}

int sim_use_item(BattleSim *s, int bag_idx, int roster_idx) {
    BagSlot *slot = &s->bag[bag_idx];
    PartyMember *p = &s->roster[roster_idx];
    if (slot->count <= 0 || !p->unlocked) return 0;

    p->hp += slot->heal_hp;
    if (p->hp > p->max_hp) p->hp = p->max_hp;
    p->mp += slot->heal_mp;
    if (p->mp > p->max_mp) p->mp = p->max_mp;
    slot->count--;

    printf("[ITEM %s] Dipakai ke %s (HP: %d/%d, MP: %d/%d, sisa: %d)\n",
           slot->name, p->name, p->hp, p->max_hp, p->mp, p->max_mp, slot->count);
    return 1;
}

int sim_swap_member(BattleSim *s, int active_slot, int reserve_idx) {
    int old_id;
    if (active_slot <= 0 || active_slot >= ACTIVE_PARTY_MAX) return 0;
    if (s->swap_cooldown > 0) {
        printf("[SWAP] Masih cooldown!\n");
        return 0;
    }
    if (!s->roster[reserve_idx].unlocked || s->roster[reserve_idx].hp <= 0) return 0;

    old_id = s->active_ids[active_slot];
    s->roster[old_id].in_active = 0;
    s->active_ids[active_slot] = reserve_idx;
    s->roster[reserve_idx].in_active = 1;
    s->swap_cooldown = 3;

    printf("[SWAP] Slot %d: %s diganti %s!\n",
           active_slot, s->roster[old_id].name, s->roster[reserve_idx].name);
    return 1;
}
