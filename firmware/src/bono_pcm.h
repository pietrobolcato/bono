/* SPDX-License-Identifier: GPL-3.0-only */
/* A seek uses two neighboring anchors and two residual shapes. The same
 * tables cover sustained acoustic notes and the stereo break recording. */
#include "bono_audio_data.h"
static inline int bono_pcm_at(const uint8_t *data,unsigned at)
{
    unsigned block=at/24,i=at%24;
    const uint8_t *v=data+4*block;
    int a=bono_anchors[v[0]],z=bono_anchors[v[4]];
    int shape=bono_shapes_0[v[2]*24+i]+bono_shapes_1[v[3]*24+i];
    return a+(z-a)*(int)i/24+shape*(int)bono_scales[v[1]]/127;
}
