/*
 * Just enough JSON for matchbox's signaling messages (port/net/rtc.c): a
 * value's place in an object by its key, a string value unescaped, and a
 * string escaped.  Values are pointers into the text, which stays valid.
 */
#ifndef NET_JSON_H
#define NET_JSON_H

#include <stddef.h>

/* the value of key in the object at obj (NULL: not an object, no such key) */
const char *json_get(const char *obj, const char *key);
/* the first key of the object at obj into key (n bytes), its value (NULL: none) */
const char *json_first(const char *obj, char *key, size_t n);
/* the string at v, unescaped, malloc'd (NULL: not a string) */
char *json_string(const char *v);
/* s as a JSON string with its quotes, malloc'd */
char *json_quote(const char *s);

#endif
