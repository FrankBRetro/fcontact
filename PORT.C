/* The port for scripts and other programs, "FCONTACT". Somebody is a number from FIND or LIST, a name, or words that only one person has.
 *   FIND words          number and name of each one who has them, a line each      LIST [group]      COUNT      GROUPS
 *   ADDRESS who         as it stands on an envelope: name, street...               WORKADDRESS who
 *   NAME who            PHONE who: the first number there is                       MAIL who
 *   FIELD name who      one thing: FIELD Birthday Ann Smith                         PERSON who: all of them, Name=value, a line each
 *   ADD first last      a new one; the answer is the number                         SETFIELD name number value      DELETE number
 *   SHOW who            chooses somebody in the window                              CHOSEN: the number of the one that is chosen
 *   IMPORT path         EXPORT path        .VCF or .CSV                              BIRTHDAYS [days]: who has one in the next days, 30 if not told
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#include "FCONTACT.H"
#include <strex.h>

static char *out;
static long used, room;

static void add(const char *s)
{
    long n = strlen(s);
    if (used + n + 2 > room)
    {
        char *q = realloc(out, room = (room + n) * 3 / 2 + 400);
        if (!q)
        {
            return;
        }
        out = q;
    }
    if (used)
    {
        out[used++] = '\n';
    }
    strcpy(out + used, s);
    used += n;
}

static long given(void)
{
    strex_result(out ? out : "");
    free(out);
    out = NULL;
    used = room = 0;
    return STREX_OK;
}

static int is(const char *a, const char *b)
{
    return !stricmp(a, b);
}

/* the field at the beginning of the text, which goes on behind it; -1: none */
static int field_at(char **s)
{
    char *p = *s, *e = p + strcspn(p, " ");
    int i;
    for (i = 0; i < SHOWN; i++)
    {
        if (strlen(field_name[i]) == e - p && !strnicmp(field_name[i], p, e - p))
        {
            *s = e + strspn(e, " ");
            return i;
        }
    }
    return -1;
}

static long command(char *cmd, char *arg)
{
    const char *why = "";
    char b[400], t[90];
    PERSON *p;
    int i, f = 0;
    if (is(cmd, "FIND") || is(cmd, "LIST"))
    {
        for (i = 0; i < npeople; i++)
        {
            if (cmd[0] == 'F' ? matches(people[i], arg) : !*arg || in_group(people[i], arg))
            {
                sprintf(b, "%d %s", i + 1, name_of(people[i], t));
                add(b);
            }
        }
        return given();
    }
    if (is(cmd, "COUNT") || is(cmd, "CHOSEN"))
    {
        sprintf(b, "%d", cmd[1] == 'O' ? npeople : chosen ? number_of(chosen) : 0);
        strex_result(b);
        return STREX_OK;
    }
    if (is(cmd, "GROUPS"))
    {
        char *all = groups_of_all();
        strex_result(all ? all : "");
        free(all);
        return STREX_OK;
    }
    if (is(cmd, "ADD"))
    {
        char *s = strrchr(arg, ' ');
        if (!*arg)
        {
            return strex_fail("A name is expected.");
        }
        p = person_new();
        if (!p || !person_add(p))
        {
            person_free(p);
            return strex_fail("There is not enough memory.");
        }
        if (s)
        {
            *s++ = 0;
            set(p, FIRST, arg);
        }
        set(p, LAST, s ? s : arg);
        chosen = p;
        changed();
        sprintf(b, "%d", number_of(p));
        strex_result(b);
        return STREX_OK;
    }
    if (is(cmd, "SETFIELD"))
    {
        char *e;
        long n;
        f = field_at(&arg);
        if (f < 0)
        {
            return strex_fail("There is no such field.");
        }
        n = strtol(arg, &e, 10);
        if (e == arg || n < 1 || n > npeople)
        {
            return strex_fail("There is nobody with this number.");
        }
        p = people[n - 1];
        e += *e == ' ';
        if (f == BIRTHDAY && *e)
        {
            long d = date_parse(e);
            if (d == DATE_NONE)
            {
                return strex_fail("This is not a date.");
            }
            e = date_format(d, "%y-%m-%D", b, 20);
        }
        set(p, f, e);
        changed();
        sprintf(b, "%d", number_of(p));         /* another name can be at another place */
        strex_result(b);
        return STREX_OK;
    }
    if (is(cmd, "IMPORT"))
    {
        i = file_exists(arg) ? bring(arg, 0) : -1;
        if (i < 0)
        {
            return strex_fail("This file can't be read.");
        }
        sprintf(b, "%d", i);
        strex_result(b);
        return STREX_OK;
    }
    if (is(cmd, "EXPORT"))
    {
        return *arg && export_to(arg) ? STREX_OK : strex_fail("The file can't be written.");
    }
    if (is(cmd, "BIRTHDAYS"))
    {
        long now = date_today(), k, days = *arg ? atol(arg) : 30;
        int y, m, d, y0, m0, d0;
        for (k = now; k <= now + days && k < now + 366; k++)
        {
            date_split(k, &y0, &m0, &d0);
            for (i = 0; i < npeople; i++)
            {
                long born = date_parse(get(people[i], BIRTHDAY));
                if (born == DATE_NONE)
                {
                    continue;
                }
                date_split(born, &y, &m, &d);
                if (d == d0 && m == m0)
                {
                    char w[20];
                    sprintf(b, "%d %s %d %s", i + 1, date_format(k, "%y-%m-%D", w, 20), y0 - y, name_of(people[i], t));
                    add(b);
                }
            }
        }
        return given();
    }
    if (is(cmd, "FIELD"))
    {
        f = field_at(&arg);
        if (f < 0)
        {
            return strex_fail("There is no such field.");
        }
    }
    else if (!is(cmd, "ADDRESS") && !is(cmd, "WORKADDRESS") && !is(cmd, "NAME") && !is(cmd, "PHONE") && !is(cmd, "MAIL") && !is(cmd, "PERSON") && !is(cmd, "SHOW") && !is(cmd, "DELETE"))
    {
        return STREX_UNKNOWN;
    }
    p = who(arg, &why);
    if (!p)
    {
        return strex_fail(why);
    }
    if (is(cmd, "ADDRESS") || is(cmd, "WORKADDRESS"))
    {
        if (!*address_of(p, cmd[0] == 'W', b, sizeof b))
        {
            return strex_fail("There is no such address.");
        }
        strex_result(b);
    }
    else if (is(cmd, "NAME"))
    {
        strex_result(name_of(p, b));
    }
    else if (is(cmd, "PHONE"))
    {
        strex_result(main_phone(p));
    }
    else if (is(cmd, "MAIL"))
    {
        strex_result(get(p, p->v[MAIL] ? MAIL : WORKMAIL));
    }
    else if (is(cmd, "FIELD"))
    {
        strex_result(get(p, f));
    }
    else if (is(cmd, "PERSON"))
    {
        for (i = 0; i < SHOWN; i++)
        {
            if (p->v[i])
            {
                sprintf(b, "%s=%.340s", field_name[i], p->v[i]);
                add(b);
            }
        }
        return given();
    }
    else if (is(cmd, "SHOW"))
    {
        ctl_set_text(&main_look, "");
        ctl_set(&main_group, 0);
        chosen = p;
        show_list();
    }
    else
    {
        if (*arg < '0' || *arg > '9')
        {
            return strex_fail("DELETE needs the number, to be sure.");
        }
        person_remove(p);
        if (chosen == p)
        {
            chosen = NULL;
        }
        person_free(p);
        changed();
    }
    return STREX_OK;
}

void port_open(void)
{
    strex_open("FCONTACT", command);
}
