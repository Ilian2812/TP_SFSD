#ifndef LOVNS_ABSTRACT_MACHINE_H
#define LOVNS_ABSTRACT_MACHINE_H

#include <stdio.h>

/* ------------------------------------------------------------------ */
/*  Constantes                                                         */
/* ------------------------------------------------------------------ */
#define BLOC_SIZE   512     /* taille utile d'un bloc (octets de donnees) */
#define NIL         (-1)    /* "pas de bloc" : fin de liste / liste vide  */
#define LOVNS_OK    0
#define LOVNS_ERR   (-1)

/* ------------------------------------------------------------------ */
/*  Structures                                                         */
/* ------------------------------------------------------------------ */

/* Bloc : donnees + chainage.
 * nb   : nombre d'octets utiles dans tab (le reste est perdu : pas de
 *        chevauchement entre blocs)
 * next : indice du bloc suivant dans la liste logique, NIL si dernier */
typedef struct LOVNSBLOC
{
    int  nb;
    int  next;
    char tab[BLOC_SIZE];
} lovnsbloc;

/* En-tete : stocke au debut du fichier, charge en memoire a l'ouverture */
typedef struct LOVNSHEADER
{
    int head;         /* 1er bloc de la liste logique (NIL si vide)        */
    int tail;         /* dernier bloc de la liste logique (NIL si vide)    */
    int nb_blocs;     /* nombre de blocs physiques alloues dans le fichier */
    int nb_rec;       /* nombre d'enregistrements (non effaces)            */
    int nbinschar;    /* nombre de caracteres inseres                      */
    int nbdelchar;    /* nombre de caracteres effaces logiquement          */
    int free_head;    /* tete de la liste des blocs libres (NIL si aucun)  */
} lovnsheader;

/* Identifiants des champs de l'en-tete pour Get/Set */
typedef enum
{
    H_HEAD = 1,
    H_TAIL,
    H_NB_BLOCS,
    H_NB_REC,
    H_NBINSCHAR,
    H_NBDELCHAR,
    H_FREE_HEAD
} header_field;

/* Fichier : descripteur C + en-tete en memoire */
typedef struct LFILE
{
    FILE*       F;
    lovnsheader header;
} LFile;

/* ------------------------------------------------------------------ */
/*  Machine abstraite                                                  */
/* ------------------------------------------------------------------ */

/* mode 'N' : cree un nouveau fichier vide ; mode 'E' : ouvre un existant.
 * Retourne LOVNS_OK ou LOVNS_ERR. */
int  open_file_lovns(const char* file_name, char mode, LFile* F);

/* Ecrit l'en-tete sur disque puis ferme le fichier. */
int  close_file_lovns(LFile* F);

/* Lecture / ecriture du bloc i (0 <= i < nb_blocs). Chaque appel reussi
 * incremente le compteur de lectures / d'ecritures. */
int  read_bloc_lovns (LFile* F, int i, lovnsbloc* buf);
int  write_bloc_lovns(LFile* F, int i, const lovnsbloc* buf);

/* Alloue un bloc et retourne son indice (NIL en cas d'erreur).
 *  - s'il y a un bloc libre : le reutilise (1 lecture pour lire son next)
 *  - sinon : agrandit le fichier (nb_blocs++), aucune E/S
 * Le contenu du bloc n'est PAS ecrit : l'appelant doit faire un
 * write_bloc_lovns ensuite. */
int  alloc_bloc_lovns(LFile* F);

/* Rend le bloc i a la liste des blocs libres (1 ecriture).
 * L'appelant doit l'avoir retire de la liste logique avant. */
int  free_bloc_lovns(LFile* F, int i);

/* Acces a l'en-tete (valeurs entieres, en memoire ; ecrit a la fermeture) */
int  get_header_lovns(const LFile* F, header_field field);
void set_header_lovns(LFile* F, header_field field, int value);

/* Utilitaire : bloc vide (nb = 0, next = NIL) */
void init_bloc_lovns(lovnsbloc* buf);

/* ------------------------------------------------------------------ */
/*  Compteurs d'E/S (globaux au module, pas de variable dans le .h)    */
/* ------------------------------------------------------------------ */
void reset_io_lovns(void);
long get_nb_reads_lovns(void);
long get_nb_writes_lovns(void);

#endif /* LOVNS_ABSTRACT_MACHINE_H */
