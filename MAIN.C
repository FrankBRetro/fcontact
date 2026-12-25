/* FContact: the windows and menus.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#include "FCONTACT.H"
#include <tos.h>

PERSON *chosen;
static PERSON *editing, *deleted;               /* editing: in the dialog; NULL there: a new one */

/* ---- the list and the card ---- */

void choose(PERSON *p)
{
    chosen = p;
    menu_enable(&menu_m_change, p != NULL);
    menu_enable(&menu_m_delete, p != NULL);
    menu_enable(&menu_m_copy, p != NULL);
    menu_enable(&menu_m_copy_work, p != NULL && (p->v[WSTREET] || p->v[WTOWN]));
    ctl_redraw(&main_card);
}

/* the groups that there are, with the same one chosen */
static void show_groups(void)
{
    char now[62], *all = groups_of_all(), *t, *l;
    int i, n = 0;
    ctl_line(&main_group, now, sizeof now);
    t = all ? malloc(strlen(all) + 12) : NULL;
    if (t)
    {
        strcpy(t, "Everyone");
        if (*all)
        {
            strcat(t, "\n");
            strcat(t, all);
        }
        for (l = t, i = 0; *l; i++)
        {
            int k = strcspn(l, "\n");
            if (k == strlen(now) && !strncmp(l, now, k))
            {
                n = i;
            }
            l += k;
            l += *l == '\n';
        }
        ctl_set_text(&main_group, t);
        ctl_set(&main_group, n);
        free(t);
    }
    free(all);
}

void show_list(void)
{
    char look[34], group[62], b[130], n[90];
    int i, row = -1, all;
    sprintf(look, "%.30s", ctl_text(&main_look));
    show_groups();
    ctl_line(&main_group, group, sizeof group);
    all = ctl_value(&main_group) <= 0;
    table_clear(&main_list);
    for (i = 0; i < npeople; i++)
    {
        PERSON *p = people[i];
        if ((!all && !in_group(p, group)) || !matches(p, look))
        {
            continue;
        }
        sprintf(b, "%s\t%.30s", list_name(p, n), main_phone(p));
        if (table_add(&main_list, b, BLACK, i) < 0)
        {
            break;
        }
        if (p == chosen)
        {
            row = table_rows(&main_list) - 1;
        }
    }
    if (row < 0 && table_rows(&main_list) == 1)         /* the only one that is left while searching */
    {
        row = 0;
    }
    if (row >= 0)
    {
        ctl_set(&main_list, row);
    }
    ctl_redraw(&main_list);
    choose(row >= 0 ? people[table_tag(&main_list, row)] : NULL);
}

void changed(void)
{
    people_sort();
    if (!store())
    {
        app_say("The address book can't be written. Is the disk full or write-protected?");
    }
    show_list();
}

/* one line after another, with a word before those that need it */
static int row_y;
static void row(const char *what, const char *s, int color)
{
    int h = draw_text_height() + 2, x = 8;
    GRECT r;
    if (!*s)
    {
        return;
    }
    if (what)
    {
        draw_color(app_colours >= 16 ? DARK_GREY : BLACK);
        draw_text(x, row_y, what);
        x += draw_text_width("Mobile:  ");
    }
    draw_color(app_colours >= 16 ? color : BLACK);
    ctl_rect(&main_card, &r);
    while (*s)                                  /* long ones are folded */
    {
        int n = strcspn(s, "\n"), k = n;
        while (k > 1 && draw_textn_width(s, k) > r.w - x - 6)
        {
            k--;
        }
        if (k < n)
        {
            int m = k;
            while (m > k / 2 && s[m] != ' ')
            {
                m--;
            }
            k = m > k / 2 ? m : k;
        }
        draw_textn(x, row_y, s, k);
        row_y += h;
        s += k;
        s += *s == '\n' || *s == ' ';
    }
}

void on_card_draw(FORM *f, CONTROL *c)
{
    const PERSON *p = chosen;
    char b[400], t[90];
    long d;
    (void)f;
    (void)c;
    row_y = 6;
    if (!p)
    {
        if (!npeople)
        {
            row(NULL, "The book is empty. New... writes somebody down, Import... takes .VCF files from telephones and .CSV tables.", BLACK);
        }
        return;
    }
    draw_style(BOLD);
    row(NULL, name_of(p, t), BLACK);
    draw_style(PLAIN);
    row(NULL, get(p, TITLE), BLACK);
    if (p->v[FIRST] || p->v[LAST])
    {
        row(NULL, get(p, COMPANY), BLACK);
    }
    row_y += 4;
    row("Mobile:", get(p, MOBILE), BLUE);
    row("Home:", get(p, PHONE), BLUE);
    row("Work:", get(p, WORKPHONE), BLUE);
    row("Fax:", get(p, FAX), BLUE);
    row("Mail:", get(p, MAIL), BLUE);
    row(p->v[MAIL] ? "" : "Mail:", get(p, WORKMAIL), BLUE);
    row("Web:", get(p, WEB), BLUE);
    row_y += 4;
    if (*address_of(p, 0, b, sizeof b))
    {
        char *s = strchr(b, '\n');              /* the name stands above */
        row("Lives:", s ? s + 1 : b, BLACK);
    }
    if (*address_of(p, 1, b, sizeof b))
    {
        row("Works:", b, BLACK);
    }
    row_y += 4;
    d = date_parse(get(p, BIRTHDAY));
    if (d != DATE_NONE)
    {
        date_format(d, "%d %B %y", b, 40);
        row("Born:", b, BLACK);
    }
    row("Groups:", get(p, GROUPS), DARK_GREEN);
    row("Notes:", get(p, NOTE), BLACK);
}

void on_card_click(FORM *f, CONTROL *c)
{
    if (f->clicks > 1)
    {
        m_change(f, c);
    }
}

void on_list(FORM *f, CONTROL *c)
{
    long i = ctl_value(c);
    (void)f;
    choose(i < 0 ? NULL : people[table_tag(c, (int)i)]);
}

void on_list_open(FORM *f, CONTROL *c)
{
    on_list(f, c);
    m_change(f, c);
}

void on_look(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    show_list();
}

void on_group(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    show_list();
}

void on_main_resize(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
}

void on_main_key(FORM *f, CONTROL *c)
{
    int scan = f->keycode >> 8 & 255, k = f->keycode & 255;
    long i = ctl_value(&main_list), n = table_rows(&main_list);
    (void)c;
    if ((scan == 0x48 || scan == 0x50) && n)    /* the arrows walk through the list while one types what to find */
    {
        i = i < 0 ? 0 : i + (scan == 0x48 ? -1 : 1);
        ctl_set(&main_list, i < 0 ? 0 : i >= n ? n - 1 : i);
        ctl_redraw(&main_list);
        on_list(f, &main_list);
        f->keycode = 0;
    }
    else if (k == 13 && chosen)
    {
        m_change(NULL, NULL);
        f->keycode = 0;
    }
    else if (k == 27)
    {
        ctl_set_text(&main_look, "");
        ctl_set(&main_group, 0);
        show_list();
        f->keycode = 0;
    }
}

void on_bar(FORM *f, CONTROL *c)
{
    static const HANDLER does[] = { m_new, m_change, m_delete, NULL, m_copy, m_sheet };
    int i = (int)ctl_value(c);
    if (i >= 0 && i < 6 && does[i])
    {
        does[i](f, c);
    }
}

/* ---- the dialog ---- */

static CONTROL *const box[] = { &person_first, &person_last, &person_company, &person_title, &person_groups, &person_birthday, &person_mobile, &person_phone, &person_workphone, &person_fax, &person_mail, &person_workmail, &person_web, &person_street, &person_town, &person_region, &person_postcode, &person_country, &person_wstreet, &person_wtown, &person_wregion, &person_wpostcode, &person_wcountry };
enum { BOXES = sizeof box / sizeof *box };

void on_person_ok(FORM *f, CONTROL *c)
{
    PERSON *p;
    char b[250];
    long d = DATE_NONE;
    int i;
    (void)c;
    strcpy(b, ctl_text(&person_birthday));
    if (*b && (d = date_parse(b)) == DATE_NONE)
    {
        app_say("The birthday is not a date. 15.8.1962 and 1962-08-15 are.");
        ctl_focus(&person_birthday);
        return;
    }
    p = editing ? editing : person_new();
    if (!p)
    {
        app_say("There is not enough memory.");
        return;
    }
    for (i = 0; i < BOXES; i++)
    {
        set(p, i, ctl_text(box[i]));
    }
    if (d != DATE_NONE)
    {
        set(p, BIRTHDAY, date_format(d, "%y-%m-%D", b, 20));
    }
    sprintf(b, "%s%s%s", ctl_text(&person_note), *ctl_text(&person_note2) ? " " : "", ctl_text(&person_note2));
    set(p, NOTE, b);
    if (!p->v[FIRST] && !p->v[LAST] && !p->v[COMPANY] && !p->v[MAIL])
    {
        if (!editing)
        {
            person_free(p);
        }
        app_say("A name is needed, or a company or a mail address.");
        ctl_focus(&person_last);
        return;
    }
    if (!editing && !person_add(p))
    {
        person_free(p);
        app_say("There is not enough memory.");
        return;
    }
    chosen = p;
    form_close(f);
    changed();
}

static void edit(PERSON *p)
{
    char b[250], *q;
    int i, most;
    editing = p;
    form_title(&frm_person, p ? "Person" : "Somebody new");
    for (i = 0; i < BOXES; i++)
    {
        ctl_set_text(box[i], p ? get(p, i) : "");
    }
    sprintf(b, "%.240s", p ? get(p, NOTE) : "");        /* the notes go on in the second line */
    most = person_note.max;
    q = "";
    if ((int)strlen(b) > most)
    {
        int k = most;
        while (k > most / 2 && b[k] != ' ')
        {
            k--;
        }
        k = b[k] == ' ' ? k : most;
        q = b + k + (b[k] == ' ');
        if (b[k] == ' ')
        {
            b[k] = 0;
        }
        else
        {
            memmove(q + 1, q, strlen(q) + 1);
            *q++ = 0;
        }
    }
    ctl_set_text(&person_note, b);
    ctl_set_text(&person_note2, q);
    ctl_focus(&person_first);
    form_modal(&frm_person);
}

/* ---- the menus ---- */

void m_new(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    edit(NULL);
}

void m_change(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    if (chosen)
    {
        edit(chosen);
    }
}

void m_delete(FORM *f, CONTROL *c)
{
    char b[140], t[90];
    int i = chosen ? number_of(chosen) : 0;
    (void)f;
    (void)c;
    if (!i)
    {
        return;
    }
    sprintf(b, "Delete %.80s?", name_of(chosen, t));
    if (app_yes(b))
    {
        person_free(deleted);
        deleted = chosen;
        person_remove(chosen);
        chosen = i <= npeople ? people[i - 1] : npeople ? people[npeople - 1] : NULL;
        menu_enable(&menu_m_undelete, 1);
        changed();
    }
}

void m_undelete(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    if (deleted && person_add(deleted))
    {
        chosen = deleted;
        deleted = NULL;
        menu_enable(&menu_m_undelete, 0);
        changed();
    }
}

static void copy(int work)
{
    char b[400];
    long size;
    char *v;
    if (!chosen)
    {
        return;
    }
    if (!clip_clear())
    {
        app_say("There is no clipboard.");
        return;
    }
    v = vcf_write(&chosen, 1, &size);
    if (v)
    {
        clip_put("VCF", v, size);
        free(v);
    }
    if (!*address_of(chosen, work, b, sizeof b - 2))
    {
        name_of(chosen, b);
        if (*main_phone(chosen))
        {
            sprintf(b + strlen(b), "\n%.40s", main_phone(chosen));
        }
        if (chosen->v[MAIL])
        {
            sprintf(b + strlen(b), "\n%.80s", chosen->v[MAIL]);
        }
    }
    {
        char t[440], *o = t, *s;
        for (s = b; *s; s++)                    /* lines as Atari texts have them */
        {
            if (*s == '\n')
            {
                *o++ = '\r';
            }
            *o++ = *s;
        }
        strcpy(o, "\r\n");
        clip_put("TXT", t, strlen(t));
    }
}

void m_copy(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    copy(0);
}

void m_copy_work(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    copy(1);
}

void m_paste(FORM *f, CONTROL *c)
{
    char *b = clip_get("VCF", NULL);
    (void)f;
    (void)c;
    if (b)
    {
        if (vcf_read(b))
        {
            changed();
        }
    }
    else if ((b = clip_get("CSV", NULL)) != NULL && csv_read(b) > 0)
    {
        changed();
    }
    free(b);
}

void m_find(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    form_front(&frm_main);
    ctl_focus(&main_look);
}

void m_order(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    town_last = !town_last;
    menu_check(&menu_m_order, town_last);
    set_setting_number("postcode.first", town_last);
    ctl_redraw(&main_card);
}

void m_names(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    surname_first = !surname_first;
    menu_check(&menu_m_names, surname_first);
    set_setting_number("surname.first", surname_first);
    people_sort();
    show_list();
}

/* ---- files ---- */

static void name_book(const char *path)
{
    char b[70];
    sprintf(book_path, "%.139s", path);
    sprintf(b, "FContact - %.50s", file_name(path));
    form_title(&frm_main, b);
    set_setting_text("book", book_path);
}

int bring(const char *path, int say)
{
    char b[180], *t;
    const char *e = strrchr(path, '.');
    int n;
    graf_mouse(BUSYBEE, NULL);
    if (e && !stricmp(e, ".CSV"))
    {
        t = file_read(path, NULL);
        n = t ? csv_read(t) : -1;
        free(t);
    }
    else
    {
        n = vcf_load(path);
    }
    graf_mouse(ARROW, NULL);
    if (n > 0)
    {
        changed();
    }
    if (say)
    {
        if (n < 0)
        {
            sprintf(b, "%.40s is not an address file. FContact reads .VCF, and .CSV with names such as First, Last and Phone in its first line.", file_name(path));
        }
        else
        {
            sprintf(b, n == 1 ? "One person was added or renewed." : "%d people were added or renewed.", n);
        }
        app_say(b);
    }
    return n;
}

int export_to(const char *path)
{
    const char *e = strrchr(path, '.');
    char *b;
    long size;
    int ok;
    b = e && !stricmp(e, ".CSV") ? csv_write(people, npeople, &size) : vcf_write(people, npeople, &size);
    ok = b && file_write(path, b, size);
    free(b);
    if (ok)
    {
        share_changed(path);
    }
    return ok;
}

static void given(const char *path)
{
    if (stricmp(path, book_path) && (strchr(path, '\\') || stricmp(path, file_name(book_path))))
    {
        bring(path, 1);
    }
}

void on_drop(FORM *f, CONTROL *c)
{
    const char *s = drop_text();
    char p[140];
    (void)f;
    (void)c;
    if (*drop_kind() == '.')
    {
        char *t = strdup(s);
        if (t && (strstr(t, "BEGIN:VCARD") ? vcf_read(t) : 0))
        {
            changed();
        }
        free(t);
        return;
    }
    while (*s)
    {
        int n = strcspn(s, "\n");
        if (n < 139)
        {
            sprintf(p, "%.*s", n, s);
            given(p);
        }
        s += n;
        s += *s == '\n';
    }
}

void m_open(FORM *f, CONTROL *c)
{
    char p[140], *t;
    (void)f;
    (void)c;
    strcpy(p, book_path);
    if (!file_pick(p, "Another book: one that is there, or a new name", "*.VCF") || !*file_name(p))
    {
        return;
    }
    if (!strchr(file_name(p), '.'))
    {
        strcat(p, ".VCF");
    }
    t = file_read(p, NULL);
    if (t && *t && !strstr(t, "BEGIN:VCARD"))
    {
        app_say("This is not an address book.");
        free(t);
        return;
    }
    chosen = NULL;
    people_clear();
    if (t)
    {
        vcf_read(t);
        free(t);
    }
    people_sort();
    name_book(p);
    show_list();
}

void m_import(FORM *f, CONTROL *c)
{
    static char p[140];
    (void)f;
    (void)c;
    if (file_pick(p, "Add the people of a .VCF or .CSV file", "*.*") && *file_name(p))
    {
        bring(p, 1);
    }
}

void m_export(FORM *f, CONTROL *c)
{
    char p[140] = "PEOPLE.VCF";
    (void)f;
    (void)c;
    if (file_pick(p, "Write .VCF for telephones, .CSV for spreadsheets", "*.*") && *file_name(p) && (!file_exists(p) || app_yes("This file is there already. Replace it?")) && !export_to(p))
    {
        app_say("The file can't be written.");
    }
}

int to_program(const char *program)
{
    char p[150], *b;
    long size;
    int cal = !strcmp(program, "FCAL"), ok;
    b = cal ? birthdays(&size) : csv_write(people, npeople, &size);
    clip_clear();
    ok = b && file_write(clip_path(cal ? "ICS" : "CSV", p), b, size);
    free(b);
    return !ok ? -1 : share_open(program, p);
}

static void send(const char *program, const char *name)
{
    char b[100];
    int ok = to_program(program);
    if (ok < 0)
    {
        app_say("There is no clipboard to put it in.");
    }
    else if (!ok)
    {
        sprintf(b, "%s was not found in the folder of programs. It is in the clipboard now.", name);
        app_say(b);
    }
}

void m_sheet(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    send("FSHEET", "FSheet");
}

void m_birthdays(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    send("FCAL", "FCal");
}

void m_quit(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    app_quit();
}

void on_main_close(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    app_quit();
}

/* ---- the start ---- */

void start(void)
{
    char p[140];
    sprintf(p, "%c:", 'A' + Dgetdrv());
    Dgetpath(p + 2, 0);
    if (p[strlen(p) - 1] != '\\')
    {
        strcat(p, "\\");
    }
    strcat(p, "FCONTACT.VCF");
    strcpy(p, setting_text("book", p));
    town_last = (int)setting_number("postcode.first", 0);
    surname_first = (int)setting_number("surname.first", 1);
    vcf_load(p);
    people_sort();
    if (!setting_text("window main", NULL))
    {
        GRECT r;
        wind_rect(0, WF_WORKXYWH, &r);
        form_place(&frm_main, r.x, r.y, r.w > 640 ? 640 : r.w, r.h > 400 ? 400 : r.h);
    }
    form_show(&frm_main);
    name_book(p);
    menu_check(&menu_m_order, town_last);
    menu_check(&menu_m_names, surname_first);
    show_list();
    ctl_focus(&main_look);
    share_files(given);
    port_open();
}
