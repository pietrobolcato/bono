// SPDX-License-Identifier: GPL-3.0-only
// Temporary performance state. Only a negotiated RUN enables the extra messages.
// Audio latches the phrase once per bar. The UI loop reads one aligned word.
typedef union {
    struct { int8_t x,y; uint8_t weight,shape; };
    uint32_t word;
} sy_guide_t;
typedef struct { sy_guide_t guide; uint8_t pocket,pitch[4]; } sy_route_t;
static volatile uint32_t sy_direction;
static struct {
    sy_route_t offer,bar;
    unsigned stamp;
    uint8_t seat,note,played,changed,ready,enabled;
} duet;
static void sy_clear_phrase(void){
    sy_direction=0;
    duet.ready=duet.seat=duet.note=duet.bar.pocket=0;
}
