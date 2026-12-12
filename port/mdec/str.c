/* FutureTankSR: the .STR demuxer (port/mdec/str.h). */
#include "str.h"

#include <stdlib.h>
#include <string.h>

static uint16_t le16(const uint8_t *p) {
    return (uint16_t)(p[0] | p[1] << 8);
}

static uint32_t le32(const uint8_t *p) {
    return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

int psx_sector_view(const uint8_t *sector, size_t size, PsxSector *out) {
    const uint8_t *sub;
    if (size == PSX_SECTOR_RAW) {
        if (sector[15] != 2) /* the header's mode */
            return 0;
        sub = sector + 16;
    } else if (size == PSX_SECTOR_XA) {
        sub = sector;
    } else {
        return 0;
    }
    out->file = sub[0];
    out->channel = sub[1];
    out->submode = sub[2];
    out->coding = sub[3];
    out->data = sub + 8;
    return 1;
}

void psx_str_parse_header(const uint8_t *p, PsxStrHeader *h) {
    h->magic = le16(p);
    h->type = le16(p + 2);
    h->sector = le16(p + 4);
    h->sectors = le16(p + 6);
    h->frame = le32(p + 8);
    h->size = le32(p + 12);
    h->width = le16(p + 16);
    h->height = le16(p + 18);
    memcpy(h->rest, p + 20, sizeof h->rest);
}

void psx_str_init(PsxStrDemux *d) {
    memset(d, 0, sizeof *d);
}

void psx_str_free(PsxStrDemux *d) {
    free(d->frame);
    free(d->done);
    memset(d, 0, sizeof *d);
}

static void grow(uint8_t **buf, size_t *cap, size_t need) {
    if (*cap >= need)
        return;
    *buf = realloc(*buf, need);
    if (!*buf)
        abort();
    *cap = need;
}

int psx_str_feed(PsxStrDemux *d, const uint8_t *sector, size_t size) {
    PsxSector s;
    PsxStrHeader h;

    if (!psx_sector_view(sector, size, &s))
        return PSX_STR_NONE;
    if (s.submode & PSX_SUBMODE_AUDIO)
        return (s.submode & PSX_SUBMODE_FORM2) ? PSX_STR_AUDIO : PSX_STR_DATA;
    if (s.submode & PSX_SUBMODE_FORM2)
        return PSX_STR_DATA;
    psx_str_parse_header(s.data, &h);
    if (h.magic != 0x0160 || (h.type & 0x7FFF) != 1 || !h.sectors || h.sectors > 64 ||
        h.sector >= h.sectors)
        return PSX_STR_DATA;

    if (d->number != h.frame || d->sectors != h.sectors) {
        if (d->number && d->have_count)
            d->dropped++;
        d->number = h.frame;
        d->sectors = h.sectors;
        memset(d->have, 0, sizeof d->have);
        d->have_count = 0;
        grow(&d->frame, &d->frame_cap, (size_t)h.sectors * PSX_STR_PAYLOAD);
    }
    if (!d->have[h.sector]) {
        d->have[h.sector] = 1;
        d->have_count++;
        memcpy(d->frame + (size_t)h.sector * PSX_STR_PAYLOAD, s.data + PSX_STR_HEADER, PSX_STR_PAYLOAD);
        if (h.sector == 0)
            d->header = h;
    }
    if (d->have_count < d->sectors)
        return PSX_STR_NONE;

    /* complete */
    size_t total = (size_t)d->sectors * PSX_STR_PAYLOAD;
    grow(&d->done, &d->done_cap, total);
    memcpy(d->done, d->frame, total);
    d->done_header = d->header;
    d->done_size = d->header.size < total ? d->header.size : total;
    d->number = 0;
    d->have_count = 0;
    memset(d->have, 0, sizeof d->have);
    return PSX_STR_FRAME;
}

const uint8_t *psx_str_frame(const PsxStrDemux *d, size_t *size, PsxStrHeader *header) {
    if (size)
        *size = d->done_size;
    if (header)
        *header = d->done_header;
    return d->done;
}
