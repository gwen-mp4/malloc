/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   test_common.h                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/26 12:13:31 by gwen              #+#    #+#             */
/*   Updated: 2026/12/26 12:13:36 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

/*
** test_common.h : socle commun aux trois suites de tests
**
**   test_malloc.c   : malloc / free
**   test_realloc.c  : realloc
**   test_mixed.c    : malloc + realloc + free ensemble (gros blocs, stress, fuites)
**   test_threads.c  : thread-safety (bonus) : se compile avec -pthread
**
** Chaque suite est un executable. Elle se compile avec test_common.c.
**
** PARTIE A : le contrat de malloc/free/realloc, valable pour n'importe quelle
**            implementation correcte. Elle DOIT passer telle quelle avec la
**            glibc (compiler avec -DGLIBC_MODE) : c'est ce qui valide les
**            tests eux-memes.
** PARTIE B : ce qui est propre a TON projet (seuils TINY/SMALL, show_alloc_mem,
**            free de pointeurs invalides, realloc sur place).
**
** Chaque test tourne dans un processus enfant : un segfault, un abort ou une
** boucle infinie est signale sans arreter les autres tests.
**
** Compilation (toujours en -O0 : sinon le compilateur peut supprimer des
** paires malloc/free qu'il juge inutiles). Exemple pour test_malloc, a
** repeter pour test_realloc et test_mixed :
**   glibc  : cc -O0 -fno-builtin -Wall -Wextra -Werror -DGLIBC_MODE \
**               test/test_malloc.c test/test_common.c -o test_malloc_glibc
**   projet : cc -O0 -fno-builtin -Wall -Wextra -Werror \
**               test/test_malloc.c test/test_common.c \
**               -L. -lft_malloc -Wl,-rpath,'$ORIGIN' -o test_malloc
** Lancement : (ulimit -v 1000000; ./test_malloc [filtre | list | demo])
**
** ./test_malloc            tous les tests de la suite
** ./test_malloc demo       affiche show_alloc_mem pour le comparer au sujet
** ./test_malloc list       liste les titres des tests sans les lancer
** ./test_malloc <texte>    n'execute que les tests dont le titre contient ce texte
**   exemples : realloc | show_alloc_mem | "double free" | "B6 " (avec l'espace)
*/

#ifndef TEST_COMMON_H
# define TEST_COMMON_H

# include <errno.h>
# include <limits.h>
# include <stddef.h>
# include <stdint.h>
# include <stdlib.h>
# include <string.h>
# include <sys/mman.h>
# include <unistd.h>

/* ===================== Configuration : a adapter a TON projet ===================== */

# ifndef CFG_TINY_MAX
#  define CFG_TINY_MAX			128		/* plus grande taille TINY (incluse)  */
# endif
# ifndef CFG_SMALL_MAX
#  define CFG_SMALL_MAX			1024	/* plus grande taille SMALL (incluse) */
# endif
# ifndef CFG_ZERO_RETURNS_NULL
#  define CFG_ZERO_RETURNS_NULL	1		/* malloc(0) renvoie NULL ? (0 = pointeur valide) */
# endif
# ifndef CFG_SHRINK_IN_PLACE
#  define CFG_SHRINK_IN_PLACE	1		/* realloc qui rentre dans le bloc : meme pointeur */
# endif
# ifndef CFG_CHECK_ERRNO
#  define CFG_CHECK_ERRNO		0		/* errno == ENOMEM apres un echec (la glibc le fait) */
# endif
# ifndef CFG_CATEGORY_ORDER
#  define CFG_CATEGORY_ORDER	1		/* show_alloc_mem affiche TINY, puis SMALL, puis LARGE */
# endif
# ifndef CFG_TIMEOUT_SEC
#  define CFG_TIMEOUT_SEC		60
# endif
/* Chaque valeur peut etre changee a la compilation : -DCFG_TINY_MAX=256 -DCFG_ZERO_RETURNS_NULL=0 ... */

/* =============================== Types et donnees =============================== */

# define MAX_PTRS		20000
# define SIZES_COUNT	58
# define MIX_COUNT		(SIZES_COUNT - 3)
# define HUGE_COUNT		18

typedef struct s_bad
{
	int		failed;
	size_t	n;
	size_t	m;
	int		pair;
}	t_bad;

typedef struct s_slot
{
	unsigned char	*ptr;
	size_t			size;
	unsigned char	tag;
	char			section;
}	t_slot;

typedef void	(*t_test)(void);

typedef struct s_entry
{
	const char	*title;
	t_test		fn;
}	t_entry;

extern int			g_failed;
extern uint64_t		g_seed;
extern void			*g_ptrs[MAX_PTRS];
extern size_t		g_lens[MAX_PTRS];
extern const size_t	g_sizes[SIZES_COUNT];
extern const size_t	g_huge[HUGE_COUNT];

/* ================================ Outils communs ================================ */

void			put_str(const char *s);
void			put_num(size_t n);
void			check(int ok, const char *name);
void			note(t_bad *bad, int ok, size_t n);
void			note_pair(t_bad *bad, int ok, size_t n, size_t m);
void			report(const t_bad *bad, const char *name);

uint64_t		next_rand(void);
unsigned char	pat(unsigned char tag, size_t i);
void			fill(void *p, size_t n, unsigned char tag);
int				verify(const void *p, size_t n, unsigned char tag);
int				is_aligned(const void *p);

int				works(size_t n);
int				still_works(void);
int				fails(size_t n);
int				zero_alloc_ok(void);
int				limit_is_effective(void);
size_t			mix_size(size_t i);
size_t			random_size(void);
char			expected_section(size_t n);
int				has_overlap(const t_slot *slots, int count);

/* Lance toutes les entrees (filtre, list, demo en argument) et affiche le recapitulatif. */
int				run_suite(const char *name, const t_entry *tests, size_t count,
					int argc, char **argv);

/* ========================= Outils de la partie B (projet) ========================= */

# ifndef GLIBC_MODE

typedef struct s_stats
{
	size_t	total;
	size_t	blocks;
	size_t	sum;
	int		has_total;
	int		sorted;
	int		coherent;
	int		cats_ok;
}	t_stats;

void			show_alloc_mem(void);

extern int		g_global;
extern char		g_why[256];
extern t_stats	g_base;

void			capture(void);
const char		*capture_text(void);
t_stats			snapshot(void);
int				state_is(size_t blocks, size_t bytes);
int				has_block(const void *p, size_t n, char cat);
int				show_matches(const t_slot *slots, int count);

# endif

#endif