/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* The few libc routines the compiler may call implicitly (struct copies,
 * zeroing). Freestanding: no other libc. */
void *memset(void *d, int c, unsigned n)
{
    unsigned char *p = d;
#if AMBPLUS
    /* Audio scratch and quiet stereo halves are usually word aligned.
     * Never widen an unaligned store or touch padding past the buffer. */
    typedef uint32_t fill_word __attribute__((may_alias));
    if (n >= 16u && !((uintptr_t)p & 3u)) {
        fill_word value = (uint32_t)(unsigned char)c * 0x01010101u;
        do {
            fill_word *q = (fill_word *)p;
            q[0] = q[1] = q[2] = q[3] = value;
            n -= 16u;
            p += 16u;
        } while (n >= 16u);
    }
#endif
    while (n--)
        *p++ = (unsigned char)c;
    return d;
}

void *memcpy(void *d, const void *s, unsigned n)
{
    unsigned char *p = d;
    const unsigned char *q = s;
#if AMBPLUS
    /* The audio thread copies voice states during a handoff. Keep arbitrary
     * alignment legal, and use native words for aligned, nonoverlapping data. */
    typedef unsigned int copy_word __attribute__((may_alias));
    if (n >= sizeof(copy_word) && !(((uintptr_t)p | (uintptr_t)q) & (sizeof(copy_word)-1u))) {
        while (n >= sizeof(copy_word)) {
            *(copy_word *)p = *(const copy_word *)q;
            p += sizeof(copy_word);
            q += sizeof(copy_word);
            n -= sizeof(copy_word);
        }
    }
#endif
    while (n--)
        *p++ = *q++;
    return d;
}

int memcmp(const void *a, const void *b, unsigned n)
{
    const unsigned char *p = a, *q = b;
    for (; n; n--, p++, q++)
        if (*p != *q)
            return *p - *q;
    return 0;
}

static int str_eq(const char *a, const char *b)
{
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

static unsigned str_len(const char *s)
{
    unsigned n = 0;
    while (s[n])
        n++;
    return n;
}

static void str_cpy(char *d, const char *s, unsigned max)
{
    unsigned i = 0;
    while (s[i] && i + 1 < max) {
        d[i] = s[i];
        i++;
    }
    d[i] = 0;
}

/* decimal with an optional fixed point: fmt_fix(buf, -63, 1) -> "-6.3" */
static void fmt_fix(char *b, int32_t v, int decimals)
{
    char t[12];
    int n = 0, neg = v < 0, i;
    uint32_t u = (uint32_t)(neg ? -v : v);
    do {
        t[n++] = (char)('0' + u % 10u);
        u /= 10u;
        if (n == decimals)
            t[n++] = '.';
    } while (u || n <= decimals);
    if (neg)
        t[n++] = '-';
    for (i = 0; i < n; i++)
        b[i] = t[n - 1 - i];
    b[n] = 0;
}

static void fmt_int(char *b, int32_t v) { fmt_fix(b, v, 0); }

static uint32_t rng_state = 0x1234567u;
static uint32_t rng(void)
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}
