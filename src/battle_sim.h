#ifndef BATTLE_SIM_H
#define BATTLE_SIM_H

#define ROSTER_MAX 6
#define ACTIVE_PARTY_MAX 3
#define ITEM_MAX 8
#define ENEMY_MAX 4

typedef enum {
    ELEM_NONE = 0,
    ELEM_FIRE,
    ELEM_WATER,
    ELEM_WIND,
    ELEM_EARTH,
    ELEM_LIGHT,
    ELEM_DARK,
    ELEM_OMNI,
    ELEM_VOID
} ElementType;

typedef enum {
    BATTLE_REALTIME = 0,
    BATTLE_TACTICAL_PAUSE = 1
} BattleMode;

typedef enum {
    ITEM_NONE = 0,
    ITEM_POTION,
    ITEM_ETHER
} ItemId;

typedef struct {
    const char *name;
    int unlocked;
    int is_mc;
    int hp, max_hp;
    int mp, max_mp;
    int in_active;
} PartyMember;

typedef struct {
    ItemId id;
    const char *name;
    int count;
    int heal_hp;
    int heal_mp;
} BagSlot;

typedef struct {
    const char *name;
    int active;
    float x, y;
    int hp, max_hp;
    ElementType weakness;
    float burn_timer;
} EnemyUnit;

typedef struct {
    BattleMode mode;
    float atb;
    int swap_cooldown;
    int locked_enemy_id;
    ElementType blade_elem;
    int ult_void_ready;

    PartyMember roster[ROSTER_MAX];
    int active_ids[ACTIVE_PARTY_MAX];
    BagSlot bag[ITEM_MAX];
    EnemyUnit enemies[ENEMY_MAX];
} BattleSim;

void sim_init(BattleSim *s);
void sim_toggle_pause(BattleSim *s);
void sim_tick_realtime(BattleSim *s, float dt);
int  sim_lock_nearest(BattleSim *s);
int  sim_basic_slash(BattleSim *s);
int  sim_cast_locked_element(BattleSim *s, ElementType elem, int mp_cost);
int  sim_use_item(BattleSim *s, int bag_idx, int roster_idx);
int  sim_swap_member(BattleSim *s, int active_slot, int reserve_idx);
const char *elem_name(ElementType e);

#endif
