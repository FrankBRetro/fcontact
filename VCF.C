/* FContact: files. vCard (.VCF), as telephones and other computers have them, and CSV for spreadsheets.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#include "FCONTACT.H"

char book_path[140];

/* ---- letters: others have UTF-8 ---- */

static const struct { unsigned short u; unsigned char a; } letters[] =
{
    { 0xe4, 0x84 }, { 0xf6, 0x94 }, { 0xfc, 0x81 }, { 0xc4, 0x8e }, { 0xd6, 0x99 }, { 0xdc, 0x9a }, { 0xdf, 0x9e }, { 0xe9, 0x82 }, { 0xe8, 0x8a }, { 0xea, 0x88 }, { 0xeb, 0x89 },
    { 0xe0, 0x85 }, { 0xe1, 0xa0 }, { 0xe2, 0x83 }, { 0xe5, 0x86 }, { 0xe7, 0x87 }, { 0xed, 0xa1 }, { 0xec, 0x8d }, { 0xee, 0x8c }, { 0xef, 0x8b }, { 0xf3, 0xa2 }, { 0xf2, 0x95 },
    { 0xf4, 0x93 }, { 0xfa, 0xa3 }, { 0xf9, 0x97 }, { 0xfb, 0x96 }, { 0xf1, 0xa4 }, { 0xc9, 0x90 }, { 0xa3, 0x9c }, { 0xb0, 0xf8 }, { 0xa7, 0xdd }, { 0xa9, 0xbd }, { 0xe6, 0x91 },
    { 0x2019, '\'' }, { 0x2018, '\'' }, { 0x201c, '"' }, { 0x201d, '"' }, { 0x2013, '-' }, { 0x2014, '-' }, { 0xa0, ' ' }, { 0, 0 }
};

/* ---- writing ---- */

typedef struct OUT
{
    char *b;
    long n, room;
    int bad, col;
} OUT;

static void put(OUT *o, int c)
{
    if (o->n + 2 > o->room)
    {
        char *q = realloc(o->b, o->room = o->room * 3 / 2 + 1000);
        if (!q)
        {
            o->bad = 1;
            return;
        }
        o->b = q;
    }
    o->b[o->n++] = c;
    o->b[o->n] = 0;
}

/* a line; lines longer than 75 go on in the next one, after a space */
static void line(OUT *o, const char *name, const char *s, int text)
{
    int i, col = strlen(name) + 1;
    while (*name)
    {
        put(o, *name++);
    }
    put(o, ':');
    for (; *s; s++)
    {
        int c = *s & 255, u = 0;
        if (col > 70)
        {
            put(o, '\r');
            put(o, '\n');
            put(o, ' ');
            col = 1;
        }
        if (text && (c == '\\' || c == ';' || c == ','))
        {
            put(o, '\\');
            col++;
        }
        if (text && c == '\n')
        {
            put(o, '\\');
            c = 'n';
        }
        if (c >= 128)
        {
            for (i = 0; letters[i].u && letters[i].a != c; i++)
            {
            }
            u = letters[i].u ? letters[i].u : '?';
        }
        if (u >= 128)
        {
            put(o, 0xc0 | u >> 6);
            c = 0x80 | (u & 63);
        }
        put(o, u && u < 128 ? u : c);
        col++;
    }
    put(o, '\r');
    put(o, '\n');
}

/* parts with ; between them, which is not a letter then */
static void parts(OUT *o, const char *name, const char *const *v, int n)
{
    char b[600];
    int i, k = 0;
    const char *s;
    for (i = 0; i < n; i++)
    {
        for (s = v[i]; *s && k < 590; s++)
        {
            if (*s == ';' || *s == ',' || *s == '\\')
            {
                b[k++] = '\\';
            }
            b[k++] = *s;
        }
        if (i < n - 1)
        {
            b[k++] = ';';
        }
    }
    b[k] = 0;
    line(o, name, b, 0);
}

static void some(OUT *o, const char *name, const PERSON *p, int f)
{
    if (p->v[f])
    {
        line(o, name, p->v[f], 1);
    }
}

static void address(OUT *o, const char *name, const PERSON *p, int k)
{
    const char *v[7];
    v[0] = v[1] = "";
    v[2] = get(p, STREET + k);
    v[3] = get(p, TOWN + k);
    v[4] = get(p, REGION + k);
    v[5] = get(p, POSTCODE + k);
    v[6] = get(p, COUNTRY + k);
    if (*v[2] || *v[3] || *v[4] || *v[5] || *v[6])
    {
        parts(o, name, v, 7);
    }
}

char *vcf_write(PERSON **list, int n, long *size)
{
    OUT o;
    int i;
    char b[90];
    const char *v[5];
    memset(&o, 0, sizeof o);
    put(&o, 0);
    o.n = 0;
    for (i = 0; i < n; i++)
    {
        const PERSON *p = list[i];
        line(&o, "BEGIN", "VCARD", 0);
        line(&o, "VERSION", "3.0", 0);
        some(&o, "UID", p, UID);
        v[0] = get(p, LAST);
        v[1] = get(p, FIRST);
        v[2] = v[3] = v[4] = "";
        parts(&o, "N", v, 5);
        line(&o, "FN", name_of(p, b), 1);
        some(&o, "ORG", p, COMPANY);
        some(&o, "TITLE", p, TITLE);
        if (p->v[GROUPS])                       /* here the commas are between them */
        {
            line(&o, "CATEGORIES", p->v[GROUPS], 0);
        }
        some(&o, "BDAY", p, BIRTHDAY);
        some(&o, "TEL;TYPE=CELL", p, MOBILE);
        some(&o, "TEL;TYPE=HOME", p, PHONE);
        some(&o, "TEL;TYPE=WORK", p, WORKPHONE);
        some(&o, "TEL;TYPE=FAX", p, FAX);
        some(&o, "EMAIL;TYPE=HOME", p, MAIL);
        some(&o, "EMAIL;TYPE=WORK", p, WORKMAIL);
        some(&o, "URL", p, WEB);
        address(&o, "ADR;TYPE=HOME", p, 0);
        address(&o, "ADR;TYPE=WORK", p, WSTREET - STREET);
        some(&o, "NOTE", p, NOTE);
        if (p->v[REST])
        {
            const char *s;
            for (s = p->v[REST]; *s; s++)
            {
                put(&o, *s);
            }
        }
        line(&o, "END", "VCARD", 0);
    }
    if (o.bad)
    {
        free(o.b);
        return NULL;
    }
    *size = o.n;
    return o.b;
}

int store(void)
{
    long size;
    char *b;
    int ok;
    graf_mouse(BUSYBEE, NULL);
    b = vcf_write(people, npeople, &size);
    ok = b && file_write(book_path, b, size);
    free(b);
    graf_mouse(ARROW, NULL);
    return ok;
}

/* ---- reading ---- */

/* UTF-8 to the Atari's letters, and \n \, \; as they are meant */
static void take(char *to, const char *s, int size)
{
    int n = 0, i;
    for (; *s && n < size - 1; s++)
    {
        int c = *s & 255;
        long u;
        if (c == '\\' && s[1])
        {
            c = *++s;
            c = c == 'n' || c == 'N' ? '\n' : c;
        }
        else if (c >= 0xc0 && (s[1] & 0xc0) == 0x80)
        {
            int more = c >= 0xf0 ? 3 : c >= 0xe0 ? 2 : 1;
            u = c & (0x3f >> more);
            while (more-- && (s[1] & 0xc0) == 0x80)
            {
                u = u << 6 | (*++s & 63);
            }
            for (i = 0; letters[i].u && letters[i].u != u; i++)
            {
            }
            c = letters[i].u ? letters[i].a : '?';
        }
        to[n++] = c;
    }
    to[n] = 0;
}

/* what stands before the next ; that is not a letter. *s goes behind it */
static void part(char **s, char *b, int size)
{
    char *q = *s, was;
    while (*q && *q != ';')
    {
        q += *q == '\\' && q[1] ? 2 : 1;
    }
    was = *q;
    *q = 0;
    take(b, *s, size);
    *s = was ? q + 1 : q;
}

/* does it say TYPE=what, or only what as older files do? */
static int typed(const char *head, const char *what)
{
    int n = strlen(what);
    for (; *head; head++)
    {
        if ((*head == ';' || *head == '=' || *head == ',' || *head == '"') && !strnicmp(head + 1, what, n) && !isalpha(head[1 + n]))
        {
            return 1;
        }
    }
    return 0;
}

/* =C3=A4 */
static void unquote(char *s)
{
    char *o = s, h[3];
    h[2] = 0;
    while (*s)
    {
        if (*s == '=' && isxdigit(s[1]) && isxdigit(s[2]))
        {
            h[0] = s[1];
            h[1] = s[2];
            *o++ = (char)strtol(h, NULL, 16);
            s += 3;
        }
        else
        {
            *o++ = *s++;
        }
    }
    *o = 0;
}

/* somebody who has been read goes into the book, or is a newer one of somebody who is there */
static int accept(PERSON *p)
{
    int i;
    for (i = 0; p->v[UID] && i < npeople; i++)
    {
        if (people[i]->v[UID] && !strcmp(people[i]->v[UID], p->v[UID]))
        {
            PERSON t = *people[i];
            *people[i] = *p;
            *p = t;
            person_free(p);
            return 1;
        }
    }
    if (!person_add(p))
    {
        person_free(p);
        return 0;
    }
    return 1;
}

static void first_free(PERSON *p, int f, int other, const char *s)
{
    if (!p->v[f])
    {
        set(p, f, s);
    }
    else if (other >= 0 && !p->v[other])
    {
        set(p, other, s);
    }
}

int vcf_read(char *t)
{
    static char b[300];
    PERSON *p = NULL;
    char *q, *o, *l, *v, *head;
    int n = 0, i, k, quoted = 0, has_name = 0;
    for (q = o = t; *q; q++)                    /* lines that go on are joined */
    {
        if (*q == '\n' && (q[1] == ' ' || q[1] == '\t'))
        {
            if (o > t && o[-1] == '\r')
            {
                o--;
            }
            if (o > t && o[-1] == '=')          /* quoted-printable: there the space belongs to the text */
            {
                o--;
                continue;
            }
            q++;
            continue;
        }
        *o++ = *q;
    }
    *o = 0;
    for (l = t; *l; l = q)
    {
        q = l + strcspn(l, "\r\n");
        while (*q == '\r' || *q == '\n')
        {
            *q++ = 0;
        }
        v = l;
        for (i = 0; *v && (*v != ':' || i); v++)
        {
            i ^= *v == '"';
        }
        if (!*v)
        {
            continue;
        }
        *v++ = 0;
        head = l;
        for (i = 0; l[i] && l[i] != ';' && l[i] != '.'; i++)
        {
        }
        if (l[i] == '.')                        /* item1.TEL */
        {
            head = l + i + 1;
        }
        k = strcspn(head, ";");
        quoted = typed(head, "QUOTED-PRINTABLE");
        while (quoted && *v && v[strlen(v) - 1] == '=' && *q)   /* such lines go on after a = */
        {
            char *e = v + strlen(v) - 1, *m = q;
            i = strcspn(m, "\r\n");
            memmove(e, m, i);
            q = m + i;
            while (*q == '\r' || *q == '\n')
            {
                q++;
            }
            e[i] = 0;
        }
        if (quoted)
        {
            unquote(v);
        }
#define IS(name) (k == sizeof name - 1 && !strnicmp(head, name, k))
        if (IS("BEGIN"))
        {
            person_free(p);
            p = person_new();
            has_name = 0;
            if (!p)
            {
                return n;
            }
            continue;
        }
        if (!p)
        {
            continue;
        }
        if (IS("END"))
        {
            if (p->v[LAST] || p->v[FIRST] || p->v[COMPANY] || p->v[MAIL])
            {
                n += accept(p);
            }
            else
            {
                person_free(p);
            }
            p = NULL;
        }
        else if (IS("N"))
        {
            part(&v, b, 60);
            set(p, LAST, b);
            part(&v, b, 60);
            set(p, FIRST, b);
            has_name = p->v[LAST] || p->v[FIRST];
        }
        else if (IS("FN"))
        {
            take(b, v, 90);
            if (!has_name && !p->v[COMPANY])
            {
                char *e = strrchr(b, ' ');
                if (e)
                {
                    *e++ = 0;
                    set(p, FIRST, b);
                }
                set(p, LAST, e ? e : b);
            }
        }
        else if (IS("ORG"))
        {
            part(&v, b, 90);
            if (!has_name && p->v[LAST])        /* the FN before was the company's name */
            {
                set(p, LAST, "");
                set(p, FIRST, "");
            }
            set(p, COMPANY, b);
        }
        else if (IS("ADR"))
        {
            int w = typed(head, "WORK") ? WSTREET - STREET : 0;
            char more[90];
            part(&v, more, 60);                 /* box and flat go before the street */
            part(&v, b, 60);
            if (*b)
            {
                sprintf(more + strlen(more), "%s%.40s", *more ? ", " : "", b);
            }
            part(&v, b, 120);
            if (*more)
            {
                memmove(b + strlen(more) + 2, b, strlen(b) + 1);
                memcpy(b, more, strlen(more));
                memcpy(b + strlen(more), ", ", 2);
            }
            for (o = b; *o; o++)
            {
                if (*o == '\n')
                {
                    *o = ' ';
                    memmove(o + 1, o, strlen(o) + 1);
                    *o = ',';
                }
            }
            set(p, STREET + w, b);
            for (i = TOWN; i <= COUNTRY; i++)
            {
                part(&v, b, 90);
                set(p, i + w, b);
            }
        }
        else if (IS("TEL"))
        {
            take(b, v, 60);
            if (!strnicmp(b, "tel:", 4))
            {
                memmove(b, b + 4, strlen(b) - 3);
            }
            if (typed(head, "FAX"))
            {
                first_free(p, FAX, -1, b);
            }
            else if (typed(head, "CELL"))
            {
                first_free(p, MOBILE, PHONE, b);
            }
            else if (typed(head, "WORK"))
            {
                first_free(p, WORKPHONE, PHONE, b);
            }
            else
            {
                first_free(p, PHONE, MOBILE, b);
            }
        }
        else if (IS("EMAIL"))
        {
            take(b, v, 90);
            first_free(p, typed(head, "WORK") ? WORKMAIL : MAIL, typed(head, "WORK") ? MAIL : WORKMAIL, b);
        }
        else if (IS("BDAY"))
        {
            long d;
            if (strlen(v) >= 8 && !strchr(v, '-'))              /* 19620815 */
            {
                sprintf(b, "%.4s-%.2s-%.2s", v, v + 4, v + 6);
            }
            else
            {
                sprintf(b, "%.10s", v);
            }
            d = date_parse(b);
            if (d != DATE_NONE)
            {
                set(p, BIRTHDAY, date_format(d, "%y-%m-%D", b, 20));
            }
        }
        else if (IS("CATEGORIES"))
        {
            take(b, v, 90);
            set(p, GROUPS, b);
        }
        else if (IS("TITLE") || IS("URL") || IS("NOTE") || IS("UID"))
        {
            take(b, v, 250);
            set(p, IS("TITLE") ? TITLE : IS("URL") ? WEB : IS("NOTE") ? NOTE : UID, b);
        }
        else if (!IS("VERSION") && !IS("PRODID") && !IS("REV"))         /* a picture, for example: it is kept as it is */
        {
            long have = strlen(get(p, REST)), more = strlen(l) + strlen(v);
            char *m = more < 60000 ? realloc(p->v[REST], have + more + 4 + more / 70 * 3) : NULL;
            if (m)
            {
                p->v[REST] = m;
                m += have;
                m += sprintf(m, "%s:", l);
                for (i = 0; *v; v++, i++)
                {
                    if (i == 70)
                    {
                        *m++ = '\r';
                        *m++ = '\n';
                        *m++ = ' ';
                        i = 0;
                    }
                    *m++ = *v;
                }
                strcpy(m, "\r\n");
            }
        }
    }
    person_free(p);
    return n;
}

int vcf_load(const char *path)
{
    char *b = file_read(path, NULL);
    int n;
    if (!b)
    {
        return -1;
    }
    n = strstr(b, "BEGIN:VCARD") || strstr(b, "begin:vcard") ? vcf_read(b) : *b ? -1 : 0;
    free(b);
    return n;
}

/* ---- for spreadsheets ---- */

static void field(OUT *o, const char *s, int last)
{
    int quoted = s[strcspn(s, ",;\"")] != 0;
    if (quoted)
    {
        put(o, '"');
    }
    for (; *s; s++)
    {
        put(o, *s == '\n' ? ' ' : *s);
        if (*s == '"')
        {
            put(o, '"');
        }
    }
    if (quoted)
    {
        put(o, '"');
    }
    if (last)
    {
        put(o, '\r');
        put(o, '\n');
    }
    else
    {
        put(o, ',');
    }
}

char *csv_write(PERSON **list, int n, long *size)
{
    OUT o;
    int i, k;
    memset(&o, 0, sizeof o);
    for (k = 0; k < SHOWN; k++)
    {
        field(&o, field_name[k], k == SHOWN - 1);
    }
    for (i = 0; i < n; i++)
    {
        for (k = 0; k < SHOWN; k++)
        {
            field(&o, get(list[i], k), k == SHOWN - 1);
        }
    }
    *size = o.n;
    if (o.bad)
    {
        free(o.b);
        return NULL;
    }
    return o.b;
}

/* the next field of a line. 0: it was the last one */
static int cell(char **s, char *b, int size, int comma)
{
    char *p = *s;
    int n = 0, quoted = *p == '"';
    p += quoted;
    while (*p && (quoted || (*p != comma && *p != '\r' && *p != '\n')))
    {
        if (quoted && *p == '"')
        {
            if (p[1] != '"')
            {
                quoted = 0;
                p++;
                continue;
            }
            p++;
        }
        if (n < size - 1)
        {
            b[n++] = *p == '\n' ? ' ' : *p;
        }
        p++;
    }
    b[n] = 0;
    if (*p == comma)
    {
        *s = p + 1;
        return 1;
    }
    p += *p == '\r';
    p += *p == '\n';
    *s = p;
    return 0;
}

/* our own names, and what other programs call them */
static int field_of(const char *s)
{
    static const struct { const char *n; int f; } more[] =
    {
        { "First name", FIRST }, { "Given name", FIRST }, { "Last name", LAST }, { "Surname", LAST }, { "Family name", LAST }, { "Name", LAST }, { "Organization", COMPANY }, { "Organisation", COMPANY },
        { "Job title", TITLE }, { "Group", GROUPS }, { "Categories", GROUPS }, { "Birth date", BIRTHDAY }, { "Mobile phone", MOBILE }, { "Cell", MOBILE }, { "Telephone", PHONE }, { "Tel", PHONE },
        { "Home phone", PHONE }, { "Business phone", WORKPHONE }, { "Work phone", WORKPHONE }, { "Business fax", FAX }, { "Home fax", FAX }, { "E-mail", MAIL }, { "E-mail address", MAIL }, { "Email", MAIL },
        { "E-mail 2 address", WORKMAIL }, { "Web page", WEB }, { "Website", WEB }, { "Address", STREET }, { "Home street", STREET }, { "City", TOWN }, { "Home city", TOWN }, { "State", REGION },
        { "County", REGION }, { "Home state", REGION }, { "Zip", POSTCODE }, { "Post code", POSTCODE }, { "Home postal code", POSTCODE }, { "Home country", COUNTRY }, { "Business street", WSTREET },
        { "Business city", WTOWN }, { "Business state", WREGION }, { "Business postal code", WPOSTCODE }, { "Business country", WCOUNTRY }, { "Notes", NOTE }, { NULL, 0 }
    };
    int i;
    for (i = 0; i < SHOWN; i++)
    {
        if (!stricmp(s, field_name[i]))
        {
            return i;
        }
    }
    for (i = 0; more[i].n; i++)
    {
        if (!stricmp(s, more[i].n))
        {
            return more[i].f;
        }
    }
    return -1;
}

int csv_read(char *t)
{
    static short what[60];
    static char b[250];
    int n = 0, cols = 0, known = 0, comma, i, go;
    PERSON *p;
    long d;
    i = strcspn(t, "\r\n");
    comma = memchr(t, '\t', i) ? '\t' : memchr(t, ';', i) && !memchr(t, ',', i) ? ';' : ',';
    do
    {
        go = cell(&t, b, sizeof b, comma);
        if (cols < 60)
        {
            what[cols] = field_of(b);
            known += what[cols] >= 0;
            cols++;
        }
    }
    while (go);
    if (!known)
    {
        return -1;
    }
    while (*t)
    {
        p = person_new();
        if (!p)
        {
            break;
        }
        i = 0;
        do
        {
            go = cell(&t, b, sizeof b, comma);
            if (i < cols && what[i] >= 0 && *b && !p->v[what[i]])
            {
                if (what[i] == BIRTHDAY && (d = date_parse(b)) != DATE_NONE)
                {
                    date_format(d, "%y-%m-%D", b, 20);
                }
                set(p, what[i], b);
            }
            i++;
        }
        while (go);
        if (p->v[LAST] || p->v[FIRST] || p->v[COMPANY] || p->v[MAIL])
        {
            n += accept(p);
        }
        else
        {
            person_free(p);
        }
    }
    return n;
}

/* a calendar with all the birthdays, every year again */
char *birthdays(long *size)
{
    OUT o;
    int i, y, m, day;
    char b[110], t[90];
    memset(&o, 0, sizeof o);
    line(&o, "BEGIN", "VCALENDAR", 0);
    line(&o, "VERSION", "2.0", 0);
    for (i = 0; i < npeople; i++)
    {
        const PERSON *p = people[i];
        long d = date_parse(get(p, BIRTHDAY));
        if (d == DATE_NONE)
        {
            continue;
        }
        date_split(d, &y, &m, &day);
        line(&o, "BEGIN", "VEVENT", 0);
        sprintf(b, "b-%.36s", get(p, UID));
        line(&o, "UID", b, 0);
        line(&o, "SUMMARY", name_of(p, t), 1);
        sprintf(b, "%04d%02d%02d", y, m, day);
        line(&o, "DTSTART;VALUE=DATE", b, 0);
        line(&o, "RRULE", "FREQ=YEARLY", 0);
        line(&o, "CATEGORIES", "Birthday", 0);
        line(&o, "END", "VEVENT", 0);
    }
    line(&o, "END", "VCALENDAR", 0);
    *size = o.n;
    if (o.bad)
    {
        free(o.b);
        return NULL;
    }
    return o.b;
}
