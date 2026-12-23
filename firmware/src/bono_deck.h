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
