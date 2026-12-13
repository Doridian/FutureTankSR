/* json.h has what this is for. */
#include <stdlib.h>
#include <string.h>

#include "json.h"

static const char *ws(const char *p) {
    while (p && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r'))
        p++;
    return p;
}

/* past the string at p (its opening quote), or NULL */
static const char *skip_string(const char *p) {
    for (p++; *p; p++) {
        if (*p == '\\') {
            if (!*++p)
                return NULL;
        } else if (*p == '"')
            return p + 1;
    }
    return NULL;
}

/* past the value at p, or NULL */
static const char *skip(const char *p) {
    int depth = 0;
    p = ws(p);
    if (!p || !*p)
        return NULL;
    do {
        p = ws(p);
        if (!p || !*p)
            return NULL;
        if (*p == '"') {
            if (!(p = skip_string(p)))
                return NULL;
        } else if (*p == '{' || *p == '[') {
            depth++;
            p++;
        } else if (*p == '}' || *p == ']') {
            if (--depth < 0)
                return NULL;
            p++;
        } else if (*p == ',' || *p == ':') {
            if (!depth)
                return NULL;
            p++;
        } else {
            /* a number, true, false, null */
            const char *s = p;
            while (*p && !strchr(" \t\r\n,:{}[]\"", *p))
                p++;
            if (p == s)
                return NULL;
        }
    } while (depth > 0);
    return p;
}

static const char *member(const char *obj, int first, const char *key, char *kbuf, size_t kn) {
    const char *p = ws(obj);
    if (!p || *p != '{')
        return NULL;
    p = ws(p + 1);
    while (p && *p == '"') {
        const char *k = p + 1, *ke = skip_string(p);
        size_t kl;
        if (!ke)
            return NULL;
        kl = (size_t)(ke - 1 - k);
        p = ws(ke);
        if (*p != ':')
            return NULL;
        p = ws(p + 1);
        if (first) {
            if (kn) {
                size_t m = kl < kn - 1 ? kl : kn - 1;
                memcpy(kbuf, k, m);
                kbuf[m] = 0;
            }
            return p;
        }
        /* (keys compared as they are written: matchbox's have no escapes) */
        if (strlen(key) == kl && !memcmp(k, key, kl))
            return p;
        p = ws(skip(p));
        if (!p || *p != ',')
            return NULL;
        p = ws(p + 1);
    }
    return NULL;
}

const char *json_get(const char *obj, const char *key) { return member(obj, 0, key, NULL, 0); }

const char *json_first(const char *obj, char *key, size_t n) { return member(obj, 1, NULL, key, n); }

static int hex4(const char *p, unsigned *v) {
    *v = 0;
    for (int i = 0; i < 4; i++) {
        char c = p[i];
        *v <<= 4;
        if (c >= '0' && c <= '9')
            *v |= (unsigned)(c - '0');
        else if (c >= 'a' && c <= 'f')
            *v |= (unsigned)(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F')
            *v |= (unsigned)(c - 'A' + 10);
        else
            return 0;
    }
    return 1;
}

char *json_string(const char *v) {
    const char *p = ws(v), *e;
    char *out, *o;
    if (!p || *p != '"' || !(e = skip_string(p)))
        return NULL;
    out = o = malloc((size_t)(e - p));
    if (!out)
        return NULL;
    for (p++; p < e - 1; p++) {
        unsigned u, lo;
        if (*p != '\\') {
            *o++ = *p;
            continue;
        }
        switch (*++p) {
        case 'n': *o++ = '\n'; break;
        case 'r': *o++ = '\r'; break;
        case 't': *o++ = '\t'; break;
        case 'b': *o++ = '\b'; break;
        case 'f': *o++ = '\f'; break;
        case 'u':
            if (!hex4(p + 1, &u)) {
                free(out);
                return NULL;
            }
            p += 4;
            if (u >= 0xD800 && u < 0xDC00 && p[1] == '\\' && p[2] == 'u' && hex4(p + 3, &lo) && lo >= 0xDC00 &&
                lo < 0xE000) {
                u = 0x10000 + ((u - 0xD800) << 10) + (lo - 0xDC00);
                p += 6;
            }
            /* (UTF-8: never longer than the escape it came from) */
            if (u < 0x80)
                *o++ = (char)u;
            else if (u < 0x800) {
                *o++ = (char)(0xC0 | u >> 6);
                *o++ = (char)(0x80 | (u & 63));
            } else if (u < 0x10000) {
                *o++ = (char)(0xE0 | u >> 12);
                *o++ = (char)(0x80 | (u >> 6 & 63));
                *o++ = (char)(0x80 | (u & 63));
            } else {
                *o++ = (char)(0xF0 | u >> 18);
                *o++ = (char)(0x80 | (u >> 12 & 63));
                *o++ = (char)(0x80 | (u >> 6 & 63));
                *o++ = (char)(0x80 | (u & 63));
            }
            break;
        default: *o++ = *p; break;      /* \" \\ \/ */
        }
    }
    *o = 0;
    return out;
}

char *json_quote(const char *s) {
    size_t n = 3;
    const unsigned char *p;
    char *out, *o;
    for (p = (const unsigned char *)s; *p; p++)
        n += *p < 0x20 ? 6 : *p == '"' || *p == '\\' ? 2 : 1;
    out = o = malloc(n);
    if (!out)
        return NULL;
    *o++ = '"';
    for (p = (const unsigned char *)s; *p; p++) {
        static const char hx[] = "0123456789abcdef";
        if (*p == '"' || *p == '\\') {
            *o++ = '\\';
            *o++ = (char)*p;
        } else if (*p == '\n') {
            *o++ = '\\';
            *o++ = 'n';
        } else if (*p == '\r') {
            *o++ = '\\';
            *o++ = 'r';
        } else if (*p < 0x20) {
            *o++ = '\\';
            *o++ = 'u';
            *o++ = '0';
            *o++ = '0';
            *o++ = hx[*p >> 4];
            *o++ = hx[*p & 15];
        } else
            *o++ = (char)*p;
    }
    *o++ = '"';
    *o = 0;
    return out;
}
