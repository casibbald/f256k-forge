/* The K2 as it stands in a living room, for the arcade games in cc8b's C: its own keyboards (the
 * optical and the mechanical one), a keyboard on the PS/2 plug, both joysticks, and RUN STOP, held
 * for a second, to leave.  Call k2_keys_start() once and k2_keys() once in each picture. */
#ifndef K2_KEYS_H
#define K2_KEYS_H

#define K2_REG(address) (*(volatile uint8_t *)(address))

/* What is held now: k2_row[r] & bit.  Rows 0-7 as the keyboard has them, 8 for the two that stand alone. */
static uint8_t k2_row[9];
static uint8_t k2_more[9];              /* the same from the PS/2 plug */
static uint8_t k2_optical, k2_stopping, k2_plug_e0, k2_plug_f0;

#define K2_IS(row, bit) ((uint8_t)((k2_row[row] | k2_more[row]) & (bit)))
#define K2_STOP   K2_IS(7, 0x80u)
#define K2_SPACE  K2_IS(7, 0x10u)
#define K2_ONE    K2_IS(7, 0x01u)
#define K2_TWO    K2_IS(7, 0x08u)
#define K2_UP     K2_IS(0, 0x80u)
#define K2_LEFT   K2_IS(0, 0x04u)
#define K2_ENTER  K2_IS(0, 0x02u)
#define K2_DOWN   K2_IS(8, 0x01u)
#define K2_RIGHT  K2_IS(8, 0x40u)
#define K2_H      K2_IS(3, 0x20u)
#define K2_X      K2_IS(2, 0x80u)
#define K2_P      K2_IS(5, 0x01u)
#define K2_W      K2_IS(1, 0x02u)
#define K2_A      K2_IS(1, 0x04u)
#define K2_S      K2_IS(1, 0x20u)
#define K2_D      K2_IS(2, 0x04u)
#define K2_Z      K2_IS(1, 0x10u)

/* The joysticks: 1 up, 2 down, 4 left, 8 right, 16 fire. */
static uint8_t k2_rest_1, k2_rest_2;    /* as they are when nobody touches them */
#define K2_STICK_1 ((uint8_t)((K2_REG(0xdc01u) ^ k2_rest_1) & 31u))
#define K2_STICK_2 ((uint8_t)((K2_REG(0xdc00u) ^ k2_rest_2) & 31u))

/* The picture as after a cold start, whatever ran before. */
static void k2_picture_clear(void)
{
    uint16_t i;
    K2_REG(1u) = 0u;
    for (i = 0u; i < 0x40u; ++i) {
        if (i < 0x10u) K2_REG(0xd000u + i) = 0u;
        K2_REG(0xd100u + i) = 0u;
        K2_REG(0xd200u + i) = 0u;
        K2_REG(0xd280u + i) = 0u;
    }
    for (i = 0u; i < 0x200u; ++i) K2_REG(0xd900u + i) = 0u;
}

static void k2_keys_start(void)
{
    uint8_t i;
    for (i = 0u; i < 9u; ++i) k2_row[i] = k2_more[i] = 0u;
    k2_stopping = k2_plug_e0 = k2_plug_f0 = 0u;
    K2_REG(0xdc02u) = 0u;               /* as the K2's own system does it */
    K2_REG(0xdc03u) = 0x7fu;
    K2_REG(0xdc01u) = 0x7fu;
    k2_rest_1 = K2_REG(0xdc01u);
    k2_rest_2 = K2_REG(0xdc00u);
    k2_optical = (uint8_t)((K2_REG(0xd6a7u) & 31u) == 0x11u && !(K2_REG(0xddc1u) & 0x80u));
    if (k2_optical) {
        K2_REG(0xdb02u) = 0u;
        K2_REG(0xdb03u) = 0u;
    } else {
        K2_REG(0xdb02u) = 0u;
        K2_REG(0xdb03u) = 0xffu;
    }
}

/* PS/2 codes, and where the same key is on the K2's own keyboard: row and bit. */
static const uint8_t k2_plug[] = {
    0x29,7,0x10, 0x16,7,0x01, 0x1e,7,0x08, 0x5a,0,0x02, 0x33,3,0x20, 0x22,2,0x80, 0x4d,5,0x01,
    0x1d,1,0x02, 0x1c,1,0x04, 0x1b,1,0x20, 0x23,2,0x04, 0x1a,1,0x10, 0
};
static const uint8_t k2_plug_arrows[] = {
    0x75,0,0x80, 0x6b,0,0x04, 0x72,8,0x01, 0x74,8,0x40, 0
};

/* To what the K2 starts with: Forge, or BASIC. */
static void k2_leave(void)
{
    uint8_t i;
    static const uint8_t silence[4] = { 0x9fu, 0xbfu, 0xdfu, 0xffu };
    for (i = 0u; i < 4u; ++i) {
        K2_REG(0xd600u) = silence[i];
        K2_REG(0xd608u) = silence[i];
        K2_REG(0xd610u) = silence[i];
    }
    K2_REG(0xd001u) = 0u;
    K2_REG(0xd000u) = 1u;
    k2_stopping = 255u;                 /* the caller waits till the key is up, then jumps */
}

static void k2_plug_keys(void)
{
    uint8_t n;
    /* With nothing in the plug a real K2 can go on saying that there is more: never wait for the end. */
    for (n = 0u; n < 32u; ++n) {
        uint8_t key, i;
        const uint8_t *at;
        if (K2_REG(0xd644u) & 1u) break;
        key = K2_REG(0xd642u);
        at = k2_plug_e0 ? k2_plug_arrows : k2_plug;
        i = 0u;
        if (key == 0xe0u) { k2_plug_e0 = 1u; continue; }
        if (key == 0xf0u) { k2_plug_f0 = 1u; continue; }
        while (at[i] && at[i] != key) i += 3u;
        if (key == 0x76u && !k2_plug_e0 && !k2_plug_f0) k2_leave();     /* Esc: a tap is enough */
        if (at[i]) {
            uint8_t row = at[i + 1u];
            if (k2_plug_f0) k2_more[row] &= (uint8_t)~at[i + 2u];
            else k2_more[row] |= at[i + 2u];
        }
        k2_plug_e0 = k2_plug_f0 = 0u;
    }
}

static void k2_keys(void)
{
    uint8_t i;
    if (k2_optical) {
        for (i = 0u; i < 32u; ++i) {
            uint8_t tag, bits, row;
            if (K2_REG(0xddc1u) & 1u) break;
            tag = K2_REG(0xddc0u);
            bits = K2_REG(0xddc0u);
            row = (uint8_t)((tag >> 4) & 7u);
            k2_row[row] = bits;
            if (row == 0u) k2_row[8] = (uint8_t)((k2_row[8] & 0x40u) | (tag & 1u));
            else if (row == 6u) k2_row[8] = (uint8_t)((k2_row[8] & 1u) | ((tag & 1u) << 6));
        }
    } else {
        uint8_t mask = 1u;
        for (i = 0u; i < 8u; ++i) {
            K2_REG(0xdb01u) = (uint8_t)~mask;
            k2_row[i] = (uint8_t)~K2_REG(0xdb00u);
            if (i == 0u) k2_row[8] = (uint8_t)((K2_REG(0xdc00u) & 0x80u) ? 0u : 1u);
            else if (i == 6u && !(K2_REG(0xdc00u) & 0x80u)) k2_row[8] |= 0x40u;
            mask <<= 1;
        }
        K2_REG(0xdb01u) = 0xffu;
    }
    k2_plug_keys();
    if (k2_stopping == 255u) return;
    if (!K2_STOP) k2_stopping = 0u;
    else if (++k2_stopping == 50u) k2_leave();
}
#endif
