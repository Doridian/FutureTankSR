/* CD-ROM XA Mode 2 sector framing: sync, header, EDC and ECC.
 *
 * tools/disc.py rebuilds the data track from user data (and each sector's
 * 8-byte subheader); this fills in the rest of every 2352-byte sector the way
 * the mastering tools did.  The Python in tools/cdsector.py does the same,
 * a few hundred times slower; the two must agree (tools/disc.py selftest).
 *
 * EDC: CRC-32 with the polynomial 0xD8018001 (reflected), initial value 0,
 * no final xor.  ECC: the Reed-Solomon product code of ECMA-130 annex A,
 * P (86 columns of 24) then Q (52 diagonals of 43), computed over the
 * sector from offset 12 with the 4-byte header taken as zero (Mode 2).
 */
#include <stddef.h>
#include <stdint.h>
#include <string.h>

static uint8_t ecc_f[256], ecc_b[256];
static uint32_t edc_lut[256];
static int ready;

static void init(void) {
    for (uint32_t i = 0; i < 256; i++) {
        uint32_t j = (i << 1) ^ ((i & 0x80) ? 0x11D : 0);
        ecc_f[i] = (uint8_t)j;
        ecc_b[i ^ j] = (uint8_t)i;
        uint32_t e = i;
        for (int k = 0; k < 8; k++)
            e = (e >> 1) ^ ((e & 1) ? 0xD8018001u : 0);
        edc_lut[i] = e;
    }
    ready = 1;
}

uint32_t cd_edc(const uint8_t *p, size_t n) {
    if (!ready)
        init();
    uint32_t edc = 0;
    while (n--)
        edc = (edc >> 8) ^ edc_lut[(edc ^ *p++) & 0xFF];
    return edc;
}

static void ecc_block(const uint8_t *src, uint32_t major_count, uint32_t minor_count,
                      uint32_t major_mult, uint32_t minor_inc, uint8_t *dest) {
    uint32_t size = major_count * minor_count;
    for (uint32_t major = 0; major < major_count; major++) {
        uint32_t index = (major >> 1) * major_mult + (major & 1);
        uint8_t a = 0, b = 0;
        for (uint32_t minor = 0; minor < minor_count; minor++) {
            uint8_t t = src[index];
            index += minor_inc;
            if (index >= size)
                index -= size;
            a ^= t;
            b ^= t;
            a = ecc_f[a];
        }
        a = ecc_b[ecc_f[a] ^ b];
        dest[major] = a;
        dest[major + major_count] = a ^ b;
    }
}

static uint8_t bcd(uint32_t v) { return (uint8_t)(((v / 10) << 4) | (v % 10)); }

/* Frame one Mode 2 sector in place.  sector[16..24) (the subheader) and the
 * user data must already be there.  form: 1 or 2; edc2: for form 2, whether
 * the EDC is written (some mastering tools leave it zero). */
void cd_frame(uint8_t *s, uint32_t lba, int form, int edc2) {
    if (!ready)
        init();
    static const uint8_t sync[12] = {0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0};
    memcpy(s, sync, 12);
    uint32_t a = lba + 150;
    s[12] = bcd(a / (60 * 75));
    s[13] = bcd((a / 75) % 60);
    s[14] = bcd(a % 75);
    s[15] = 2;
    if (form == 2) {
        uint32_t e = edc2 ? cd_edc(s + 16, 2332) : 0;
        s[2348] = e; s[2349] = e >> 8; s[2350] = e >> 16; s[2351] = e >> 24;
        return;
    }
    uint32_t e = cd_edc(s + 16, 2056);
    s[2072] = e; s[2073] = e >> 8; s[2074] = e >> 16; s[2075] = e >> 24;
    uint8_t hdr[4];
    memcpy(hdr, s + 12, 4);
    memset(s + 12, 0, 4);
    ecc_block(s + 12, 86, 24, 2, 86, s + 2076);
    ecc_block(s + 12, 52, 43, 86, 88, s + 2076 + 172);
    memcpy(s + 12, hdr, 4);
}

/* Frame n consecutive sectors; forms[i] is 1 or 2, edc2 as above. */
void cd_frame_many(uint8_t *s, uint32_t lba, const uint8_t *forms, const uint8_t *edc2, size_t n) {
    for (size_t i = 0; i < n; i++)
        cd_frame(s + i * 2352, lba + (uint32_t)i, forms[i], edc2[i]);
}
