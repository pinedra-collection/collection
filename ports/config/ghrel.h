/* ghrel.h - GitHub's answer for a repository's latest release (GET /repos/OWNER/REPO/releases/latest, JSON):
 * its tag, and of one of its files (assets) the SHA-256 GitHub names (its digest), the size and the download
 * address. Pinedra Collection's update check for the ports whose author releases them on GitHub (config.c,
 * gl_thread); tests/ghreltest.c tries it. No JSON library: the members found by their keys at the object's
 * own level (nested objects and arrays stepped over, strings with their escapes too). */
#ifndef GHREL_H
#define GHREL_H

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char tag[32];                       /* the release's tag, a version: 0.7, 0.8.2 */
    char sha[65];                       /* the file's SHA-256, 64 hex digits */
    long long size;                     /* its size in bytes */
    char url[600];                      /* where it downloads from */
} gh_asset;

static const char *gh_ws(const char *p)
{
    while (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t')
        p++;
    return p;
}

/* the end of the string whose first character (after its quote) is P: past its closing quote; NULL when
 * the text ends first */
static const char *gh_strend(const char *p)
{
    while (*p && *p != '"') {
        if (*p == '\\' && p[1])
            p++;
        p++;
    }
    return *p ? p + 1 : NULL;
}

/* past the value that starts at P: a string, an object or an array (whatever they hold), else a number,
 * true, false or null; NULL when the text ends first */
static const char *gh_value_end(const char *p)
{
    p = gh_ws(p);
    if (*p == '"')
        return gh_strend(p + 1);
    if (*p == '{' || *p == '[') {
        int depth = 0;
        for (; *p; p++) {
            if (*p == '"') {
                p = gh_strend(p + 1);
                if (!p)
                    return NULL;
                p--;
            } else if (*p == '{' || *p == '[')
                depth++;
            else if ((*p == '}' || *p == ']') && --depth == 0)
                return p + 1;
        }
        return NULL;
    }
    while (*p && *p != ',' && *p != '}' && *p != ']')
        p++;
    return p;
}

/* the value of KEY among the members of the object at OBJ (its '{'): its first character; NULL when the
 * object has no such member at its own level */
static const char *gh_member(const char *obj, const char *key)
{
    if (!obj)
        return NULL;
    const char *p = gh_ws(obj);
    if (*p != '{')
        return NULL;
    size_t kl = strlen(key);
    for (p = gh_ws(p + 1); *p == '"'; ) {
        const char *k = p + 1, *ke = gh_strend(k);
        if (!ke)
            return NULL;
        p = gh_ws(ke);
        if (*p != ':')
            return NULL;
        p = gh_ws(p + 1);
        if ((size_t)(ke - 1 - k) == kl && !strncmp(k, key, kl))
            return p;
        p = gh_value_end(p);
        if (!p)
            return NULL;
        p = gh_ws(p);
        if (*p != ',')
            return NULL;
        p = gh_ws(p + 1);
    }
    return NULL;
}

/* a string value without escapes into OUT (N bytes); 0 when V is no such string or it does not fit */
static int gh_string(const char *v, char *out, size_t n)
{
    if (!v || *v != '"')
        return 0;
    const char *e = v + 1;
    while (*e && *e != '"') {
        if (*e == '\\')
            return 0;
        e++;
    }
    if (!*e || (size_t)(e - v - 1) >= n)
        return 0;
    memcpy(out, v + 1, (size_t)(e - v - 1));
    out[e - v - 1] = 0;
    return 1;
}

/* a version as a tag holds it: two to four numbers with dots between them (0.7, 0.8.2) */
static int gh_is_version(const char *s)
{
    int parts = 0, digits = 0;
    for (; *s; s++) {
        if (isdigit((unsigned char)*s))
            digits++;
        else if (*s == '.' && digits)
            parts++, digits = 0;
        else
            return 0;
    }
    return digits > 0 && parts >= 1 && parts <= 3;
}

/* the release's notes (its body: Markdown, as its author wrote them), the escapes undone into UTF-8 (\n, \",
 * \uXXXX and its surrogate pairs; \r left out): a string of its own (malloc), NULL when there is none */
static char *gh_body(const char *json)
{
    const char *v = json ? gh_member(json, "body") : NULL;
    if (!v || *v != '"')
        return NULL;
    const char *e = gh_strend(v + 1);
    char *out = e ? malloc((size_t)(e - v)) : NULL, *o = out;
    if (!out)
        return NULL;
    for (const char *p = v + 1; p < e - 1; p++) {
        if (*p != '\\') {
            *o++ = *p;
            continue;
        }
        p++;
        if (*p == 'n')
            *o++ = '\n';
        else if (*p == 't')
            *o++ = '\t';
        else if (*p == 'r' || *p == 'b' || *p == 'f')
            ;
        else if (*p == 'u') {
            unsigned u = 0, lo = 0;
            int k;
            for (k = 1; k <= 4 && isxdigit((unsigned char)p[k]); k++)
                u = u * 16 + (unsigned)(isdigit((unsigned char)p[k]) ? p[k] - '0' : (tolower((unsigned char)p[k]) - 'a' + 10));
            if (k != 5)
                continue;                   /* (not four hex digits: left out) */
            p += 4;
            if (u >= 0xD800 && u < 0xDC00 && p[1] == '\\' && p[2] == 'u') {
                for (k = 3; k <= 6 && isxdigit((unsigned char)p[k]); k++)
                    lo = lo * 16 + (unsigned)(isdigit((unsigned char)p[k]) ? p[k] - '0' : (tolower((unsigned char)p[k]) - 'a' + 10));
                if (k == 7 && lo >= 0xDC00 && lo < 0xE000)
                    u = 0x10000 + ((u - 0xD800) << 10) + (lo - 0xDC00), p += 6;
            }
            if (u < 0x80)
                *o++ = (char)u;
            else if (u < 0x800)
                *o++ = (char)(0xC0 | u >> 6), *o++ = (char)(0x80 | (u & 0x3F));
            else if (u < 0x10000)
                *o++ = (char)(0xE0 | u >> 12), *o++ = (char)(0x80 | (u >> 6 & 0x3F)), *o++ = (char)(0x80 | (u & 0x3F));
            else
                *o++ = (char)(0xF0 | u >> 18), *o++ = (char)(0x80 | (u >> 12 & 0x3F)),
                *o++ = (char)(0x80 | (u >> 6 & 0x3F)), *o++ = (char)(0x80 | (u & 0x3F));
        } else
            *o++ = *p;                      /* \" \\ \/ */
    }
    *o = 0;
    return out;
}

/* the latest release in JSON: its tag, a version, and its file named PREFIX TAG SUFFIX (cvs2-mister-,
 * .tar.gz) with the SHA-256 GitHub names for it, a size and an address on github.com. A tag may start with a
 * "v" (hust's v0.2.1): it counts without it, and so does the file's name (ikaruga-mister-0.2.1.tar.gz). 1 when
 * all of that is there, else 0 (A cleared) */
static int gh_latest(const char *json, const char *prefix, const char *suffix, gh_asset *a)
{
    memset(a, 0, sizeof *a);
    if (!json || !gh_string(gh_member(json, "tag_name"), a->tag, sizeof a->tag))
        return 0;
    if (a->tag[0] == 'v' && isdigit((unsigned char)a->tag[1]))
        memmove(a->tag, a->tag + 1, strlen(a->tag));
    if (!gh_is_version(a->tag))
        return 0;
    char want[200], name[200], dig[80];
    snprintf(want, sizeof want, "%s%s%s", prefix, a->tag, suffix);
    const char *p = gh_member(json, "assets");
    if (!p || *p != '[')
        return 0;
    for (p = gh_ws(p + 1); *p == '{'; ) {
        if (gh_string(gh_member(p, "name"), name, sizeof name) && !strcmp(name, want)) {
            const char *sz = gh_member(p, "size");
            if (!gh_string(gh_member(p, "digest"), dig, sizeof dig) || strncmp(dig, "sha256:", 7) || strlen(dig) != 71)
                break;
            for (int i = 7; i < 71; i++)
                if (!isxdigit((unsigned char)dig[i]))
                    goto none;
            memcpy(a->sha, dig + 7, 65);
            a->size = sz && isdigit((unsigned char)*sz) ? strtoll(sz, NULL, 10) : 0;
            if (a->size <= 0 || !gh_string(gh_member(p, "browser_download_url"), a->url, sizeof a->url) ||
                strncmp(a->url, "https://github.com/", 19))
                break;
            return 1;
        }
        p = gh_value_end(p);
        if (!p)
            break;
        p = gh_ws(p);
        if (*p != ',')
            break;
        p = gh_ws(p + 1);
    }
none:
    memset(a, 0, sizeof *a);
    return 0;
}

#endif
