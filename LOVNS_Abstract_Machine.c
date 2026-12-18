#include "LOVNS_Abstract_Machine.h"

/* Compteurs d'E/S : un seul endroit pour mesurer le cout de chaque operation */
static long nb_reads  = 0;
static long nb_writes = 0;

void reset_io_lovns(void)         { nb_reads = 0; nb_writes = 0; }
long get_nb_reads_lovns(void)     { return nb_reads; }
long get_nb_writes_lovns(void)    { return nb_writes; }

/* ------------------------------------------------------------------ */
/*  Utilitaires internes                                               */
/* ------------------------------------------------------------------ */

/* Position en octets du bloc i : en-tete d'abord, puis les blocs a la suite */
static long bloc_offset(int i)
{
    return (long)sizeof(lovnsheader) + (long)i * (long)sizeof(lovnsbloc);
}

static int write_header(LFile* F)
{
    if (fseek(F->F, 0, SEEK_SET) != 0) return LOVNS_ERR;
    if (fwrite(&F->header, sizeof(lovnsheader), 1, F->F) != 1) return LOVNS_ERR;
    return LOVNS_OK;
}

static int valid_file(const LFile* F)
{
    return (F != NULL && F->F != NULL);
}

/* ------------------------------------------------------------------ */
/*  Ouverture / fermeture                                              */
/* ------------------------------------------------------------------ */

int open_file_lovns(const char* file_name, char mode, LFile* F)
{
    if (F == NULL || file_name == NULL) return LOVNS_ERR;
    F->F = NULL;

    if (mode == 'N')
    {
        F->F = fopen(file_name, "wb+");
        if (F->F == NULL) return LOVNS_ERR;

        F->header.head      = NIL;
        F->header.tail      = NIL;
        F->header.nb_blocs  = 0;
        F->header.nb_rec    = 0;
        F->header.nbinschar = 0;
        F->header.nbdelchar = 0;
        F->header.free_head = NIL;

        if (write_header(F) != LOVNS_OK)
        {
            fclose(F->F);
            F->F = NULL;
            return LOVNS_ERR;
        }
    }
    else if (mode == 'E')
    {
        F->F = fopen(file_name, "rb+");
        if (F->F == NULL) return LOVNS_ERR;

        if (fread(&F->header, sizeof(lovnsheader), 1, F->F) != 1)
        {
            fclose(F->F);
            F->F = NULL;
            return LOVNS_ERR;
        }
    }
    else
    {
        return LOVNS_ERR;   /* mode inconnu */
    }
    return LOVNS_OK;
}

int close_file_lovns(LFile* F)
{
    int res;
    if (!valid_file(F)) return LOVNS_ERR;

    res = write_header(F);
    if (fclose(F->F) != 0) res = LOVNS_ERR;
    F->F = NULL;
    return res;
}

/* ------------------------------------------------------------------ */
/*  Lecture / ecriture de blocs                                        */
/* ------------------------------------------------------------------ */

int read_bloc_lovns(LFile* F, int i, lovnsbloc* buf)
{
    if (!valid_file(F) || buf == NULL) return LOVNS_ERR;
    if (i < 0 || i >= F->header.nb_blocs) return LOVNS_ERR;

    if (fseek(F->F, bloc_offset(i), SEEK_SET) != 0) return LOVNS_ERR;
    if (fread(buf, sizeof(lovnsbloc), 1, F->F) != 1) return LOVNS_ERR;

    nb_reads++;
    return LOVNS_OK;
}

int write_bloc_lovns(LFile* F, int i, const lovnsbloc* buf)
{
    if (!valid_file(F) || buf == NULL) return LOVNS_ERR;
    if (i < 0 || i >= F->header.nb_blocs) return LOVNS_ERR;

    if (fseek(F->F, bloc_offset(i), SEEK_SET) != 0) return LOVNS_ERR;
    if (fwrite(buf, sizeof(lovnsbloc), 1, F->F) != 1) return LOVNS_ERR;

    nb_writes++;
    return LOVNS_OK;
}

/* ------------------------------------------------------------------ */
/*  Allocation / liberation                                            */
/* ------------------------------------------------------------------ */

int alloc_bloc_lovns(LFile* F)
{
    int i;
    lovnsbloc tmp;

    if (!valid_file(F)) return NIL;

    if (F->header.free_head != NIL)
    {
        /* reutilise un bloc libre : il faut lire son next pour avancer
         * la tete de la liste des blocs libres */
        i = F->header.free_head;
        if (read_bloc_lovns(F, i, &tmp) != LOVNS_OK) return NIL;
        F->header.free_head = tmp.next;
        return i;
    }

    /* sinon : nouveau bloc a la fin du fichier */
    i = F->header.nb_blocs;
    F->header.nb_blocs++;
    return i;
}

int free_bloc_lovns(LFile* F, int i)
{
    lovnsbloc tmp;

    if (!valid_file(F)) return LOVNS_ERR;
    if (i < 0 || i >= F->header.nb_blocs) return LOVNS_ERR;

    /* le bloc libere est chaine en tete de la liste des blocs libres */
    init_bloc_lovns(&tmp);
    tmp.next = F->header.free_head;
    if (write_bloc_lovns(F, i, &tmp) != LOVNS_OK) return LOVNS_ERR;

    F->header.free_head = i;
    return LOVNS_OK;
}

/* ------------------------------------------------------------------ */
/*  En-tete                                                            */
/* ------------------------------------------------------------------ */

int get_header_lovns(const LFile* F, header_field field)
{
    if (F == NULL) return NIL;
    switch (field)
    {
        case H_HEAD:      return F->header.head;
        case H_TAIL:      return F->header.tail;
        case H_NB_BLOCS:  return F->header.nb_blocs;
        case H_NB_REC:    return F->header.nb_rec;
        case H_NBINSCHAR: return F->header.nbinschar;
        case H_NBDELCHAR: return F->header.nbdelchar;
        case H_FREE_HEAD: return F->header.free_head;
        default:          return NIL;
    }
}

void set_header_lovns(LFile* F, header_field field, int value)
{
    if (F == NULL) return;
    switch (field)
    {
        case H_HEAD:      F->header.head      = value; break;
        case H_TAIL:      F->header.tail      = value; break;
        case H_NB_BLOCS:  F->header.nb_blocs  = value; break;
        case H_NB_REC:    F->header.nb_rec    = value; break;
        case H_NBINSCHAR: F->header.nbinschar = value; break;
        case H_NBDELCHAR: F->header.nbdelchar = value; break;
        case H_FREE_HEAD: F->header.free_head = value; break;
        default: break;
    }
}

void init_bloc_lovns(lovnsbloc* buf)
{
    if (buf == NULL) return;
    buf->nb   = 0;
    buf->next = NIL;
}
