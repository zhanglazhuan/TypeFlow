#include "ota_version.h"
#include <ctype.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static bool parse(const char *s, unsigned long out[3], const char **suffix)
{
    for (int i = 0; i < 3; ++i) {
        if (!isdigit((unsigned char)*s)) return false;
        char *end;
        errno = 0;
        out[i] = strtoul(s, &end, 10);
        if (errno) return false;
        s = end;
        if (i < 2 && *s == '.') { ++s; continue; }
        for (int j = i + 1; j < 3; ++j) out[j] = 0;
        break;
    }
    if (*s && *s != '-' && *s != '+') return false;
    *suffix = s;
    return true;
}

int ota_version_compare(const char *a, const char *b)
{
    unsigned long va[3], vb[3];
    const char *sa, *sb;
    if (!parse(a, va, &sa) || !parse(b, vb, &sb)) return strcmp(a, b);
    for (int i = 0; i < 3; ++i)
        if (va[i] != vb[i]) return va[i] > vb[i] ? 1 : -1;
    if (*sa != '-' || *sb != '-')
        return (*sa == '-') ? -1 : (*sb == '-') ? 1 : 0;
    ++sa; ++sb;
    while (*sa && *sa != '+' && *sb && *sb != '+') {
        size_t na = strcspn(sa, ".+"), nb = strcspn(sb, ".+");
        bool da = true, db = true;
        for (size_t i = 0; i < na; ++i) da &= isdigit((unsigned char)sa[i]) != 0;
        for (size_t i = 0; i < nb; ++i) db &= isdigit((unsigned char)sb[i]) != 0;
        if (da && db) {
            while (na > 1 && *sa == '0') { ++sa; --na; }
            while (nb > 1 && *sb == '0') { ++sb; --nb; }
            if (na != nb) return na > nb ? 1 : -1;
        } else if (da != db) return da ? -1 : 1;
        int cmp = strncmp(sa, sb, na < nb ? na : nb);
        if (cmp) return cmp;
        if (na != nb) return na > nb ? 1 : -1;
        sa += na; sb += nb;
        bool more_a = *sa == '.', more_b = *sb == '.';
        if (more_a != more_b) return more_a ? 1 : -1;
        if (!more_a) return 0;
        ++sa; ++sb;
    }
    return 0;
}
