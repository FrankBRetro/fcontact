/* FContact: the people.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#include "FCONTACT.H"

const char *const field_name[FIELDS] = { "First", "Last", "Company", "Title", "Groups", "Birthday", "Mobile", "Phone", "WorkPhone", "Fax", "Mail", "WorkMail", "Web", "Street", "Town", "Region", "Postcode", "Country", "WorkStreet", "WorkTown", "WorkRegion", "WorkPostcode", "WorkCountry", "Note", "Uid", "" };
PERSON **people;
int npeople, town_last, surname_first = 1;
static int room;

PERSON *person_new(void)
{
    static int count;
    PERSON *p = calloc(1, sizeof *p);
    char b[40];
    if (p)
    {
        sprintf(b, "fcontact-%ld-%ld-%d", date_today(), time_now(), ++count);
        set(p, UID, b);
    }
    return p;
}

void person_free(PERSON *p)
{
    int i;
    if (p)
    {
        for (i = 0; i < FIELDS; i++)
        {
            free(p->v[i]);
        }
        free(p);
    }
}

PERSON *person_copy(const PERSON *p)
{
    PERSON *n = calloc(1, sizeof *n);
    int i;
    for (i = 0; n && i < FIELDS; i++)
    {
        if (p->v[i] && !set(n, i, p->v[i]))
        {
            person_free(n);
            return NULL;
        }
    }
    return n;
}

const char *get(const PERSON *p, int f)
{
    return p->v[f] ? p->v[f] : "";
}

int set(PERSON *p, int f, const char *s)
{
    char *n = NULL;
    int k;
    while (*s == ' ' && f != REST)
    {
        s++;
    }
    if (*s)
    {
        n = strdup(s);
        if (!n)
        {
            return 0;
        }
        for (k = strlen(n); f != REST && k > 0 && n[k - 1] == ' '; k--)
        {
            n[k - 1] = 0;
        }
    }
    free(p->v[f]);
    p->v[f] = n;
    return 1;
}

/* ---- names ---- */

char *name_of(const PERSON *p, char *b)
{
    sprintf(b, "%.40s%s%.40s", get(p, FIRST), p->v[FIRST] && p->v[LAST] ? " " : "", get(p, LAST));
    if (!*b)
    {
        sprintf(b, "%.80s", p->v[COMPANY] ? get(p, COMPANY) : p->v[MAIL] ? get(p, MAIL) : "?");
    }
    return b;
}

char *list_name(const PERSON *p, char *b)
{
    if (!surname_first || !p->v[LAST])
    {
        return name_of(p, b);
    }
    sprintf(b, "%.40s%s%.40s", get(p, LAST), p->v[FIRST] ? ", " : "", get(p, FIRST));
    return b;
}

const char *main_phone(const PERSON *p)
{
    return get(p, p->v[MOBILE] ? MOBILE : p->v[PHONE] ? PHONE : WORKPHONE);
}

/* ---- the book ---- */

static int before(const void *a, const void *b)
{
    char x[90], y[90];
    return stricmp(list_name(*(PERSON **)a, x), list_name(*(PERSON **)b, y));
}

void people_sort(void)
{
    if (npeople > 1)
    {
        qsort(people, npeople, sizeof *people, before);
    }
}

int person_add(PERSON *p)
{
    if (npeople == room)
    {
        PERSON **q = realloc(people, (room + 50) * sizeof *q);
        if (!q)
        {
            return 0;
        }
        people = q;
        room += 50;
    }
    people[npeople++] = p;
    return 1;
}

int number_of(const PERSON *p)
{
    int i;
    for (i = 0; i < npeople; i++)
    {
        if (people[i] == p)
        {
            return i + 1;
        }
    }
    return 0;
}

void person_remove(PERSON *p)
{
    int i = number_of(p);
    if (i)
    {
        memmove(people + i - 1, people + i, (npeople - i) * sizeof *people);
        npeople--;
    }
}

void people_clear(void)
{
    while (npeople)
    {
        person_free(people[--npeople]);
    }
}

/* ---- looking for somebody ---- */

static int contains(const char *s, const char *w, int n)
{
    int c = tolower(*w & 255);
    for (; *s; s++)
    {
        if (tolower(*s & 255) == c && !strnicmp(s, w, n))
        {
            return 1;
        }
    }
    return 0;
}

int matches(const PERSON *p, const char *what)
{
    int i, n;
    while (*what)
    {
        while (*what == ' ')
        {
            what++;
        }
        n = strcspn(what, " ");
        if (!n)
        {
            break;
        }
        for (i = 0; i < SHOWN && !(p->v[i] && contains(p->v[i], what, n)); i++)
        {
        }
        if (i == SHOWN)
        {
            return 0;
        }
        what += n;
    }
    return 1;
}

int in_group(const PERSON *p, const char *group)
{
    const char *s = get(p, GROUPS);
    int n, k = strlen(group);
    while (*s)
    {
        while (*s == ' ' || *s == ',')
        {
            s++;
        }
        n = strcspn(s, ",");
        if (n == k && !strnicmp(s, group, n))
        {
            return 1;
        }
        s += n;
    }
    return 0;
}

char *groups_of_all(void)
{
    char *all = malloc(1), *q, one[62];
    int i, n, k;
    if (!all)
    {
        return NULL;
    }
    *all = 0;
    for (i = 0; i < npeople; i++)
    {
        const char *s = get(people[i], GROUPS);
        while (*s)
        {
            while (*s == ' ' || *s == ',')
            {
                s++;
            }
            n = strcspn(s, ",");
            if (!n)
            {
                break;
            }
            sprintf(one, "%.*s", n > 60 ? 60 : n, s);
            s += n;
            for (q = all; *q; q += k, q += *q == '\n')          /* there already? */
            {
                k = strcspn(q, "\n");
                if (k == strlen(one) && !strnicmp(q, one, k))
                {
                    break;
                }
            }
            if (!*q)
            {
                char *more = realloc(all, strlen(all) + strlen(one) + 2);
                if (!more)
                {
                    return all;
                }
                all = more;
                if (*all)
                {
                    strcat(all, "\n");
                }
                strcat(all, one);
            }
        }
    }
    return all;
}

PERSON *who(const char *s, const char **why)
{
    static char b[60];
    char *e, t[90];
    PERSON *p = NULL;
    long n = strtol(s, &e, 10);
    int i, many = 0;
    if (e != s && !*e)
    {
        if (n > 0 && n <= npeople)
        {
            return people[n - 1];
        }
        *why = "There is nobody with this number.";
        return NULL;
    }
    for (i = 0; *s && i < npeople; i++)
    {
        if (!stricmp(name_of(people[i], t), s) || !stricmp(list_name(people[i], t), s))
        {
            return people[i];
        }
        if (matches(people[i], s))
        {
            p = people[i];
            many++;
        }
    }
    if (many == 1)
    {
        return p;
    }
    sprintf(b, many ? "There are %d of them: use FIND, and the number." : "There is nobody like this.", many);
    *why = b;
    return NULL;
}

/* ---- addresses ---- */

static void add(char *b, int size, const char *s, const char *between)
{
    int n = strlen(b);
    if (*s && n + (int)strlen(s) + 4 < size)
    {
        if (n && b[n - 1] != '\n')
        {
            strcat(b, between);
        }
        strcat(b, s);
    }
}

char *address_of(const PERSON *p, int work, char *b, int size)
{
    char t[90];
    int k = work ? WSTREET - STREET : 0;
    const char *town = get(p, TOWN + k), *code = get(p, POSTCODE + k), *region = get(p, REGION + k);
    *b = 0;
    if (!*get(p, STREET + k) && !*town && !*code)
    {
        return b;
    }
    if (work)
    {
        add(b, size, get(p, COMPANY), "\n");
    }
    if (p->v[FIRST] || p->v[LAST] || !work)
    {
        add(b, size, name_of(p, t), "\n");
    }
    add(b, size, get(p, STREET + k), "\n");
    if (town_last)                              /* 10115 Berlin */
    {
        add(b, size, code, "\n");
        add(b, size, town, *code ? " " : "\n");
        add(b, size, region, "\n");
    }
    else
    {
        add(b, size, town, "\n");
        add(b, size, region, "\n");
        add(b, size, code, "\n");
    }
    add(b, size, get(p, COUNTRY + k), "\n");
    return b;
}
