/* FutureTankSR: the movies' sectors (.STR) taken apart: video frames put
   together from their Form 1 sectors, the XA-ADPCM audio sectors handed
   on (port/mdec/README.md, "The .STR files").  For libcd's streaming
   (StSetRing, StGetNext, StFreeRing), which feeds it the sectors as the
   drive reads them; nothing here reads the disc. */
#ifndef PORT_MDEC_STR_H
#define PORT_MDEC_STR_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PSX_SECTOR_RAW     2352 /* sync, header, subheader, data, EDC/ECC */
#define PSX_SECTOR_XA      2336 /* from the subheader on (the .STR files as extracted) */
#define PSX_STR_HEADER     32   /* each video sector's header */
#define PSX_STR_PAYLOAD    2016 /* the frame's bytes in each video sector */

/* the subheader's submode bits */
#define PSX_SUBMODE_EOR    0x01
#define PSX_SUBMODE_VIDEO  0x02
#define PSX_SUBMODE_AUDIO  0x04
#define PSX_SUBMODE_DATA   0x08
#define PSX_SUBMODE_FORM2  0x20
#define PSX_SUBMODE_RT     0x40
#define PSX_SUBMODE_EOF    0x80

/* A sector seen from its subheader: file, channel, submode, coding, and
   the data after the subheader's two copies (2048 bytes for Form 1, 2324
   for Form 2). */
typedef struct PsxSector {
    uint8_t file, channel, submode, coding;
    const uint8_t *data;
} PsxSector;

/* size: PSX_SECTOR_RAW or PSX_SECTOR_XA.  0 if it isn't a Mode 2 sector
   of either size. */
int psx_sector_view(const uint8_t *sector, size_t size, PsxSector *out);

/* A video sector's header (libcd's StHEADER), as the game reads it
   (include/48EB4.h's UnkStruct_80058BC0) */
typedef struct PsxStrHeader {
    uint16_t magic;    /* 0x0160 */
    uint16_t type;     /* 0x8001: MDEC frame data */
    uint16_t sector;   /* this sector's place in the frame */
    uint16_t sectors;  /* the frame's sectors */
    uint32_t frame;    /* the frame's number, from 1 */
    uint32_t size;     /* the frame's bytes (its bitstream) */
    uint16_t width, height;
    uint8_t rest[12];  /* the frame's first 8 bytes again, then zeroes */
} PsxStrHeader;

void psx_str_parse_header(const uint8_t *data, PsxStrHeader *h);

enum {
    PSX_STR_NONE,   /* nothing for the caller: a video sector taken in, or junk */
    PSX_STR_FRAME,  /* a frame is complete: psx_str_frame() */
    PSX_STR_AUDIO,  /* an XA-ADPCM sector: give it to port/xa */
    PSX_STR_DATA,   /* any other sector (not a movie's) */
};

typedef struct PsxStrDemux {
    uint8_t *frame;          /* the frame being put together */
    size_t frame_cap;
    PsxStrHeader header;     /* its first sector's (sector 0's) header */
    uint32_t number;         /* its number (0: none started) */
    uint16_t sectors;        /* its sectors, and which are in */
    uint8_t have[64];
    unsigned have_count;
    uint8_t *done;           /* the last complete frame */
    size_t done_cap, done_size;
    PsxStrHeader done_header;
    unsigned dropped;        /* frames given up on, incomplete */
} PsxStrDemux;

void psx_str_init(PsxStrDemux *d);
void psx_str_free(PsxStrDemux *d);
/* One sector as read.  A video sector of another frame than the one being
   put together drops that one (as libcd's ring does). */
int psx_str_feed(PsxStrDemux *d, const uint8_t *sector, size_t size);
/* the last complete frame: its bytes (what DecDCTvlc takes), its size
   (the header's, at most the sectors' payloads), its header */
const uint8_t *psx_str_frame(const PsxStrDemux *d, size_t *size, PsxStrHeader *header);

#ifdef __cplusplus
}
#endif

#endif /* PORT_MDEC_STR_H */
