/* FutureTankSR: the BIOS's file functions (include/psyq/libapi.h, renamed
   port_bios_* on the port) on the memory cards' device, "bu00:" (slot 1)
   and "bu10:" (slot 2), over port/host/cards.c's images, as psx-spx
   describes the BIOS's: the directory in block 0's frames 1-15 (frame i
   for block i: its state, 0x51 a file's first block, 0x52 a middle one,
   0x53 its last, 0xA0 free, 0xA1-0xA3 a deleted file's; the file's size
   in the first; the next block's number, 0xFFFF in the last; the name,
   in the first only; a checksum), the files' data in blocks 1-15.

   open(name, FCREAT | blocks << 16) creates a file (the first free
   directory frames, in order; -1 when it exists or there is no room),
   open(name, FREAD/FWRITE) opens one; read and write go through the
   file's blocks in multiples of 128 bytes (a frame) from where the last
   left off, up to its size; close returns the descriptor; erase marks
   the file's frames deleted; firstfile2 and nextfile list the files whose
   names match a pattern ('?' any character, '*' the rest; an empty name
   is "*").  Everything is synchronous (the device's FASYNC isn't
   modelled: the game doesn't use it), and the card's file is written at
   the end of each call that changed the card (port_card_flush). */
#include <string.h>

#include "common.h"
#include "psyq/libapi.h"
#include "port.h"
#include "card_int.h"

#define DIR_FIRST 0x51
#define DIR_MIDDLE 0x52
#define DIR_LAST 0x53
#define DIR_FREE 0xA0
#define NAME_LEN 20 /* the directory's 21 bytes, its NUL included */
#define MAX_FILES 16
#define FD_BASE 2 /* the BIOS's 0 and 1 are the console's */

static struct {
    int open;
    int slot;
    int block; /* the first */
    s32 size;
    s32 pos;
} files[MAX_FILES];

/* the search firstfile2 started and nextfile goes on with */
static int find_slot = -1;
static int find_next;
static char find_pattern[NAME_LEN + 1];

static u32 rd32(const u8 *p) {
    return p[0] | (p[1] << 8) | (p[2] << 16) | ((u32) p[3] << 24);
}

static void wr32(u8 *p, u32 v) {
    p[0] = v;
    p[1] = v >> 8;
    p[2] = v >> 16;
    p[3] = v >> 24;
}

static u8 *dir_frame(int slot, int block) {
    return port_card_frame(slot, block);
}

static int dir_next(int slot, int block) {
    u8 *f = dir_frame(slot, block);

    return f[8] | (f[9] << 8);
}

/* "buXY:name": the slot (-1 for none) and the name after the colon */
static int parse(const char *path, const char **name) {
    if (path == NULL || strncmp(path, "bu", 2) != 0 || path[2] < '0' || path[2] > '9' || path[3] < '0' ||
        path[3] > '9' || path[4] != ':') {
        return -1;
    }
    *name = path + 5;
    return port_card_slot(((path[2] - '0') << 4) | (path[3] - '0'));
}

static int find(int slot, const char *name) {
    int i;

    for (i = 1; i < 16; i++) {
        u8 *f = dir_frame(slot, i);

        if (f[0] == DIR_FIRST && strncmp((char *) f + 0x0A, name, NAME_LEN) == 0 && strlen(name) <= NAME_LEN) {
            return i;
        }
    }
    return -1;
}

static int create(int slot, const char *name, int blocks) {
    int avail[15];
    int n = 0;
    int i;

    if (blocks <= 0) {
        blocks = 1;
    }
    if (*name == 0 || strlen(name) > NAME_LEN || find(slot, name) >= 0) {
        return -1;
    }
    for (i = 1; i < 16 && n < blocks; i++) {
        if ((dir_frame(slot, i)[0] & 0xF0) == DIR_FREE) {
            avail[n++] = i;
        }
    }
    if (n < blocks) {
        return -1;
    }
    for (i = 0; i < blocks; i++) {
        u8 *f = dir_frame(slot, avail[i]);
        int next = i + 1 < blocks ? avail[i + 1] : 0xFFFF;

        memset(f, 0, CARD_FRAME_SIZE);
        if (i == 0) {
            f[0] = DIR_FIRST;
            wr32(f + 4, (u32) blocks * CARD_BLOCK_SIZE);
            strncpy((char *) f + 0x0A, name, NAME_LEN);
        } else {
            f[0] = i + 1 < blocks ? DIR_MIDDLE : DIR_LAST;
        }
        f[8] = next;
        f[9] = next >> 8;
        port_card_checksum(f);
    }
    port_card_flush(slot);
    return avail[0];
}

s32 open(char *devname, s32 flag) {
    const char *name;
    int slot = parse(devname, &name);
    int block;
    int fd;

    if (slot < 0 || port_card_image(slot) == NULL) {
        return -1;
    }
    for (fd = 0; fd < MAX_FILES && files[fd].open; fd++) {
    }
    if (fd == MAX_FILES) {
        return -1;
    }
    block = (flag & FCREAT) ? create(slot, name, (u32) flag >> 16) : find(slot, name);
    if (block < 0) {
        return -1;
    }
    files[fd].open = 1;
    files[fd].slot = slot;
    files[fd].block = block;
    files[fd].size = (s32) rd32(dir_frame(slot, block) + 4);
    files[fd].pos = 0;
    return FD_BASE + fd;
}

s32 close(s32 fd) {
    fd -= FD_BASE;
    if (fd < 0 || fd >= MAX_FILES || !files[fd].open) {
        return -1;
    }
    files[fd].open = 0;
    return fd + FD_BASE;
}

/* n bytes from the file's position, through its blocks */
static s32 transfer(s32 fd, u8 *buf, s32 n, int writing) {
    int changed = 0;
    s32 done = 0;
    int slot;

    fd -= FD_BASE;
    if (fd < 0 || fd >= MAX_FILES || !files[fd].open || n < 0 || n % CARD_FRAME_SIZE != 0) {
        return -1;
    }
    slot = files[fd].slot;
    if (port_card_image(slot) == NULL) {
        return -1;
    }
    if (n > files[fd].size - files[fd].pos) {
        n = files[fd].size - files[fd].pos;
    }
    while (done < n) {
        int block = files[fd].block;
        int k = files[fd].pos / CARD_BLOCK_SIZE;
        s32 off = files[fd].pos % CARD_BLOCK_SIZE;
        s32 len = CARD_BLOCK_SIZE - off;
        u8 *data;

        while (k-- > 0 && block >= 1 && block < 16) {
            block = dir_next(slot, block);
        }
        if (block < 1 || block >= 16) {
            break; /* a broken chain */
        }
        if (len > n - done) {
            len = n - done;
        }
        data = port_card_frame(slot, block * (CARD_BLOCK_SIZE / CARD_FRAME_SIZE)) + off;
        if (writing) {
            if (memcmp(data, buf + done, len) != 0) {
                memcpy(data, buf + done, len);
                changed = 1;
            }
        } else {
            memcpy(buf + done, data, len);
        }
        done += len;
        files[fd].pos += len;
    }
    if (changed) {
        port_card_flush(slot);
    }
    port_card_busy(done / CARD_FRAME_SIZE);
    return done;
}

s32 read(s32 fd, void *buf, s32 n) {
    return transfer(fd, buf, n, 0);
}

s32 write(s32 fd, void *buf, s32 n) {
    return transfer(fd, buf, n, 1);
}

/* 1 when the file was there */
s32 erase(char *path) {
    const char *name;
    int slot = parse(path, &name);
    int block;
    int n;

    if (slot < 0 || port_card_image(slot) == NULL || (block = find(slot, name)) < 0) {
        return 0;
    }
    for (n = 0; n < 15 && block >= 1 && block < 16; n++) {
        u8 *f = dir_frame(slot, block);

        if (f[0] < DIR_FIRST || f[0] > DIR_LAST) {
            break;
        }
        f[0] = DIR_FREE | (f[0] & 0x0F);
        port_card_checksum(f);
        block = dir_next(slot, block);
    }
    port_card_flush(slot);
    return 1;
}

static int match(const char *pattern, const char *name) {
    int i;

    for (i = 0; i < NAME_LEN; i++) {
        if (pattern[i] == '*') {
            return 1;
        }
        if (pattern[i] == 0 || name[i] == 0) {
            return pattern[i] == name[i];
        }
        if (pattern[i] != '?' && pattern[i] != name[i]) {
            return 0;
        }
    }
    return 1;
}

static struct DIRENTRY *find_from(struct DIRENTRY *dir) {
    if (find_slot < 0 || port_card_image(find_slot) == NULL) {
        return NULL;
    }
    for (; find_next < 16; find_next++) {
        u8 *f = dir_frame(find_slot, find_next);
        char name[NAME_LEN + 1];

        memcpy(name, f + 0x0A, NAME_LEN);
        name[NAME_LEN] = 0;
        if (f[0] != DIR_FIRST || name[0] == 0 || !match(find_pattern, name)) {
            continue;
        }
        memset(dir, 0, sizeof(*dir));
        memcpy(dir->name, name, sizeof(dir->name));
        dir->attr = f[0] & 0xF0;
        dir->size = (s32) rd32(f + 4);
        dir->next = NULL;
        dir->head = find_next * (CARD_BLOCK_SIZE / CARD_FRAME_SIZE); /* the block's first frame */
        find_next++;
        return dir;
    }
    return NULL;
}

struct DIRENTRY *firstfile2(char *pattern, struct DIRENTRY *dir) {
    const char *name;

    find_slot = parse(pattern, &name);
    find_next = 1;
    if (find_slot < 0 || port_card_image(find_slot) == NULL) {
        find_slot = -1;
        return NULL;
    }
    strncpy(find_pattern, *name ? name : "*", NAME_LEN);
    find_pattern[NAME_LEN] = 0;
    /* the BIOS reads the card's directory: a hardware event, as from
       _card_read (PCSX-ReARMed's HLE BIOS does the same) */
    port_card_busy(15); /* (the directory's frames) */
    DeliverEvent(HwCARD, EvSpIOE);
    return find_from(dir);
}

void port_bu_changed(int slot) {
    int i;

    for (i = 0; i < MAX_FILES; i++) {
        if (files[i].open && files[i].slot == slot) {
            files[i].open = 0;
        }
    }
    if (find_slot == slot) {
        find_slot = -1;
    }
}

struct DIRENTRY *nextfile(struct DIRENTRY *dir) {
    return find_from(dir);
}
