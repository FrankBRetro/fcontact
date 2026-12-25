/* FContact, an address book for the Atari. Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#ifndef FCONTACT_H
#define FCONTACT_H
#include "FORMS.H"
#include <formlow.h>
#include <date.h>
#include <draw.h>
#include <drag.h>
#include <easy.h>
#include <folder.h>
#include <share.h>
#include <table.h>
#include <toolbar.h>
#include <gem.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* what is known about somebody: all of it texts. The order is that of field_name */
enum { FIRST, LAST, COMPANY, TITLE, GROUPS, BIRTHDAY, MOBILE, PHONE, WORKPHONE, FAX, MAIL, WORKMAIL, WEB, STREET, TOWN, REGION, POSTCODE, COUNTRY, WSTREET, WTOWN, WREGION, WPOSTCODE, WCOUNTRY, NOTE, UID, REST, FIELDS, SHOWN = UID };
typedef struct PERSON
{
    char *v[FIELDS];                            /* NULL: empty. REST: lines of a file that we do not understand, but keep */
} PERSON;
extern const char *const field_name[FIELDS];    /* FIRST, LAST... as scripts and tables have them */

/* PEOPLE.C */
extern PERSON **people;                         /* sorted by name */
extern int npeople, town_last, surname_first;
PERSON *person_new(void);                       /* not in the book yet; NULL: no memory */
PERSON *person_copy(const PERSON *p);
void  person_free(PERSON *p);
const char *get(const PERSON *p, int field);    /* "" if it is empty */
int   set(PERSON *p, int field, const char *s); /* 0: no memory */
int   person_add(PERSON *p);                    /* into the book. 0: no memory */
void  person_remove(PERSON *p);                 /* out of it, not freed */
void  people_clear(void);
void  people_sort(void);
int   number_of(const PERSON *p);               /* from 1; 0: not in the book */
char *name_of(const PERSON *p, char *b);        /* "Ann Smith", or the company; b: 90 letters */
char *list_name(const PERSON *p, char *b);      /* "Smith, Ann" */
const char *main_phone(const PERSON *p);
char *address_of(const PERSON *p, int work, char *b, int size);          /* with the name, a line each. "" if there is none */
int   matches(const PERSON *p, const char *what);           /* is every word of it somewhere in there? */
int   in_group(const PERSON *p, const char *group);
char *groups_of_all(void);                      /* a line each; free it */
PERSON *who(const char *s, const char **why);   /* a number, a name or words that only one has; NULL and why */

/* VCF.C */
extern char book_path[140];
int   vcf_read(char *t);                        /* how many were added or renewed; the text is changed */
char *vcf_write(PERSON **list, int n, long *size);
int   vcf_load(const char *path);               /* -1: it can't be read */
int   csv_read(char *t);                        /* the first line tells what the columns are. -1: it does not */
char *csv_write(PERSON **list, int n, long *size);
int   store(void);                              /* the book itself */
char *birthdays(long *size);                    /* as a calendar */

/* MAIN.C */
extern PERSON *chosen;
void  show_list(void);                          /* after any change */
void  choose(PERSON *p);
void  changed(void);                            /* sorts, writes the file, shows it */
int   bring(const char *path, int say);         /* imports a file; how many */
int   export_to(const char *path);
int   to_program(const char *program);          /* FSHEET or FCAL */

/* PORT.C */
void  port_open(void);
#endif
