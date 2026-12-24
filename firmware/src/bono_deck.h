/* SPDX-License-Identifier: GPL-3.0-only */
/* Performance controls are ephemeral. The UI writes the two offsets and
 * posts requests. The mixer snapshots a gesture before distributing parts.
 * No control or sample here is part of the song or the Flow seed. */
static struct {
    volatile int8_t floor,filter,send,request;
    volatile int8_t throwing,fill;
    volatile uint8_t drop,roll,armed;
    uint8_t hits,kit,slot,active,capture,tap;
    int8_t gain[4];
    unsigned end,timeout,echo,interval,len;
    int32_t pole[4][2],hp,tone;
    uint8_t lift[4];
} deck;
static void deck_attack(unsigned k);
static void deck_clock(unsigned phase);
static int deck_gain(unsigned k,int level);

/* Live offsets never enter amb_piece_t. Each lane owns its own gesture. */
enum { R_KIT=1, R_SUB, R_REPLY, R_BED, R_CUT };
typedef struct {
    volatile int8_t v[3],next,shot;
    uint8_t kind,slot,heard,pitch;
    uint16_t extras,hits;
    int8_t depth,tint,shelf;
    int32_t pole;
} ride_t;
static ride_t ride[4];
static unsigned ride_phase,ride_kick;
static int ride_hats(unsigned k);
