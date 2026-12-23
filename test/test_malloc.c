/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   test_malloc.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/21 12:19:27 by gwen              #+#    #+#             */
/*   Updated: 2026/12/23 11:45:47 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

/*
** test_malloc.c : tests de malloc / free / realloc / show_alloc_mem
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
** paires malloc/free qu'il juge inutiles) :
**   glibc  : cc -O0 -fno-builtin -Wall -Wextra -Werror -DGLIBC_MODE test/test_malloc.c -o test_glibc
**   projet : cc -O0 -fno-builtin -Wall -Wextra -Werror test/test_malloc.c -L. -lft_malloc -Wl,-rpath,'$ORIGIN' -o test_malloc
** Lancement : (ulimit -v 1000000; ./test_malloc [filtre | demo])
*/

/*
** Liste de commandes non exhaustive pour executer les tests
**
** ./test_malloc	        tous les tests
** ./test_malloc demo	    affiche show_alloc_mem pour le comparer au sujet
** ./test_malloc list	    liste les titres des tests sans les lancer
**
** ./test_malloc <texte>	n'exécute que les tests dont le titre contient ce texte
** Exemple pour la commande ci-dessus:
** - realloc
** - show_alloc_mem
** - double free
** - "B8 " (ne pas oublie l'espace)
** etc...
*/

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

/* ===================== Configuration : a adapter a TON projet ===================== */

#ifndef CFG_TINY_MAX
# define CFG_TINY_MAX			128		/* plus grande taille TINY (incluse)  */
#endif
#ifndef CFG_SMALL_MAX
# define CFG_SMALL_MAX			1024	/* plus grande taille SMALL (incluse) */
#endif
#ifndef CFG_ZERO_RETURNS_NULL
# define CFG_ZERO_RETURNS_NULL	1		/* malloc(0) renvoie NULL ? (0 = pointeur valide) */
#endif
#ifndef CFG_SHRINK_IN_PLACE
# define CFG_SHRINK_IN_PLACE	1		/* realloc qui rentre dans le bloc : meme pointeur */
#endif
#ifndef CFG_CHECK_ERRNO
# define CFG_CHECK_ERRNO		0		/* errno == ENOMEM apres un echec (la glibc le fait) */
#endif
#ifndef CFG_TIMEOUT_SEC
# define CFG_TIMEOUT_SEC		60
#endif
/* Chaque valeur peut etre changee a la compilation : -DCFG_TINY_MAX=256 -DCFG_ZERO_RETURNS_NULL=0 ... */

/* =============================== Outils communs =============================== */

#define MAX_PTRS 20000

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

static int			g_failed;
static int			g_list_only;
static int			g_bad_count;
static const char	*g_bad_titles[64];
static const char	*g_filter;
static uint64_t		g_seed = 88172645463325252ULL;
static void			*g_ptrs[MAX_PTRS];
static size_t		g_lens[MAX_PTRS];

static const size_t	g_sizes[] = {
	1, 2, 3, 7, 8, 9, 15, 16, 17, 24, 31, 32, 33, 48, 63, 64, 65, 100,
	127, 128, 129, 200, 255, 256, 257, 500, 511, 512, 513, 1000, 1023,
	1024, 1025, 1500, 2047, 2048, 2049, 4000, 4031, 4032, 4033, 4095,
	4096, 4097, 5000, 8128, 8129, 8191, 8192, 8193, 10000, 65535, 65536,
	65537, 100000, 1000000, 1048577, 5000000
};
#define SIZES_COUNT (sizeof(g_sizes) / sizeof(g_sizes[0]))
#define MIX_COUNT (SIZES_COUNT - 3)

static const size_t	g_huge[] = {
	SIZE_MAX, SIZE_MAX - 1, SIZE_MAX - 15, SIZE_MAX - 16, SIZE_MAX - 31,
	SIZE_MAX - 32, SIZE_MAX - 63, SIZE_MAX - 64, SIZE_MAX - 4095,
	SIZE_MAX - 4096, SIZE_MAX - 8191, SIZE_MAX - 65536, SIZE_MAX / 2 + 1,
	SIZE_MAX / 2, ((size_t)1 << 62), ((size_t)1 << 60), ((size_t)1 << 56),
	((size_t)1 << 50)
};
#define HUGE_COUNT (sizeof(g_huge) / sizeof(g_huge[0]))

static void	put_str(const char *s)
{
	ssize_t	ret = write(1, s, strlen(s));

	(void)ret;
}

static void	put_num(size_t n)
{
	char	buf[21];
	size_t	i = sizeof(buf);

	do {
		buf[--i] = (char)('0' + n % 10);
		n /= 10;
	} while (n);
	ssize_t	ret = write(1, buf + i, sizeof(buf) - i);

	(void)ret;
}

static void	check(int ok, const char *name)
{
	put_str(ok ? "✅[OK]   " : "❌[FAIL] ");
	put_str(name);
	put_str("\n");
	if (!ok)
		g_failed++;
}

static void	note(t_bad *bad, int ok, size_t n)
{
	if (ok || bad->failed)
		return ;
	bad->failed = 1;
	bad->n = n;
}

static void	note_pair(t_bad *bad, int ok, size_t n, size_t m)
{
	if (ok || bad->failed)
		return ;
	note(bad, 0, n);
	bad->m = m;
	bad->pair = 1;
}

static void	report(const t_bad *bad, const char *name)
{
	put_str(bad->failed ? "❌[FAIL] " : "✅[OK]   ");
	put_str(name);
	if (bad->failed)
	{
		put_str(" (taille ");
		put_num(bad->n);
		if (bad->pair)
		{
			put_str(" -> ");
			put_num(bad->m);
		}
		put_str(")");
		g_failed++;
	}
	put_str("\n");
}

static uint64_t	next_rand(void)
{
	g_seed ^= g_seed << 13;
	g_seed ^= g_seed >> 7;
	g_seed ^= g_seed << 17;
	return g_seed;
}

/* Motif dependant de la position : detecte aussi les decalages et les copies mal placees. */
static unsigned char	pat(unsigned char tag, size_t i)
{
	return (unsigned char)(tag * 29u + i * 7u + (i >> 9));
}

static void	fill(void *p, size_t n, unsigned char tag)
{
	unsigned char	*bytes = p;

	for (size_t i = 0; i < n; i++)
		bytes[i] = pat(tag, i);
}

static int	verify(const void *p, size_t n, unsigned char tag)
{
	const unsigned char	*bytes = p;

	for (size_t i = 0; i < n; i++)
		if (bytes[i] != pat(tag, i))
			return 0;
	return 1;
}

static int	is_aligned(const void *p)
{
	return ((uintptr_t)p % 16) == 0;
}

/* malloc + ecriture complete + relecture + free */
static int	works(size_t n)
{
	unsigned char	*p = malloc(n);
	int				ok;

	if (!p)
		return 0;
	fill(p, n, (unsigned char)n);
	ok = is_aligned(p) && verify(p, n, (unsigned char)n);
	free(p);
	return ok;
}

static int	still_works(void)
{
	return works(24) && works(700) && works(9000);
}

static int	fails(size_t n)
{
	void	*p = malloc(n);

	if (!p)
		return 1;
	free(p);
	return 0;
}

/* malloc(0) : NULL ou pointeur unique, aligne, liberable. */
static int	zero_alloc_ok(void)
{
	void	*a = malloc(0);
	void	*b = malloc(0);
	int		ok;

	ok = (!a || is_aligned(a)) && (!b || is_aligned(b)) && !(a && a == b);
	free(a);
	free(b);
	return ok;
}

/* ================== PARTIE A : contrat malloc / free / realloc ================== */

static void	test_sizes_each(void)
{
	t_bad	bad = {0, 0, 0, 0};

	for (size_t i = 0; i < SIZES_COUNT; i++)
		note(&bad, works(g_sizes[i]), g_sizes[i]);
	report(&bad, "malloc : tailles de bornes (1 o a 5 Mo), alignees sur 16, ecriture complete");
}

static void	test_sizes_together(void)
{
	void	*p[SIZES_COUNT];
	t_bad	bad = {0, 0, 0, 0};

	for (size_t i = 0; i < SIZES_COUNT; i++)
	{
		p[i] = malloc(g_sizes[i]);
		note(&bad, p[i] != NULL && is_aligned(p[i]), g_sizes[i]);
		if (p[i])
			fill(p[i], g_sizes[i], (unsigned char)(i + 1));
	}
	report(&bad, "malloc : 58 tailles vivantes en meme temps, toutes non NULL et alignees");
	bad = (t_bad){0, 0, 0, 0};
	for (size_t i = 0; i < SIZES_COUNT; i++)
		note(&bad, p[i] != NULL && verify(p[i], g_sizes[i], (unsigned char)(i + 1)), g_sizes[i]);
	report(&bad, "malloc : aucune allocation n'ecrase une autre");
	for (size_t i = SIZES_COUNT; i-- > 0;)
		free(p[i]);
	check(still_works(), "malloc : toujours fonctionnel apres tout liberer");
}

static void	test_dense(void)
{
	t_bad	bad = {0, 0, 0, 0};

	for (size_t n = 1; n <= 2100; n++)
	{
		g_ptrs[n - 1] = malloc(n);
		note(&bad, g_ptrs[n - 1] != NULL && is_aligned(g_ptrs[n - 1]), n);
		if (g_ptrs[n - 1])
			fill(g_ptrs[n - 1], n, (unsigned char)n);
	}
	report(&bad, "malloc(1) a malloc(2100) tous vivants : non NULL et alignes");
	bad = (t_bad){0, 0, 0, 0};
	for (size_t n = 1; n <= 2100; n++)
		note(&bad, g_ptrs[n - 1] != NULL && verify(g_ptrs[n - 1], n, (unsigned char)n), n);
	report(&bad, "malloc(1) a malloc(2100) : aucun chevauchement, aucun octet ecrase");
	for (size_t n = 2100; n >= 1; n--)
		free(g_ptrs[n - 1]);
}

static void	test_zero_and_free_null(void)
{
	check(zero_alloc_ok(), "malloc(0) : NULL ou pointeur unique, aligne et liberable");
	check(still_works(), "malloc fonctionne apres malloc(0)");
	free(NULL);
	free(NULL);
	free(NULL);
	check(still_works(), "free(NULL) repete : sans effet");
}

static void	test_huge_sizes(void)
{
	t_bad	bad = {0, 0, 0, 0};

	for (size_t i = 0; i < HUGE_COUNT; i++)
	{
		volatile size_t	n = g_huge[i];

		note(&bad, fails(n), n);
	}
	report(&bad, "malloc de tailles absurdes (SIZE_MAX, SIZE_MAX-n, 2^50 a 2^63) : NULL");
	check(still_works(), "malloc fonctionne apres ces echecs");
}

static void	test_odd_types(void)
{
	volatile int		i_neg = -1;
	volatile int		i_min = INT_MIN;
	volatile short		s_neg = -1;
	volatile long		l_neg = -4096;
	volatile long long	ll_min = LLONG_MIN;
	volatile char		c = 'A';
	volatile unsigned char	uc = 255;
	volatile float		f = 2.75f;
	volatile double		d_zero = -0.5;
	static const double	decimals[] = {1.0, 1.9999, 3.99, 127.9, 128.5, 128.999,
		1024.5, 1025.1, 4095.99};
	t_bad				bad = {0, 0, 0, 0};

	note(&bad, fails(i_neg), (size_t)i_neg);
	note(&bad, fails(i_min), (size_t)i_min);
	note(&bad, fails(s_neg), (size_t)s_neg);
	note(&bad, fails(l_neg), (size_t)l_neg);
	note(&bad, fails(ll_min), (size_t)ll_min);
	report(&bad, "malloc(-1), malloc(INT_MIN), short -1, long -4096, LLONG_MIN : NULL (conversion en size_t)");
	bad = (t_bad){0, 0, 0, 0};
	note(&bad, works((size_t)c), (size_t)c);
	note(&bad, works((size_t)uc), (size_t)uc);
	note(&bad, works((size_t)f), (size_t)f);
	for (size_t i = 0; i < sizeof(decimals) / sizeof(decimals[0]); i++)
	{
		volatile double	d = decimals[i];

		note(&bad, works((size_t)d), (size_t)d);
	}
	report(&bad, "malloc('A'), malloc(255), malloc(2.75f), malloc(3.99), malloc(128.5)... (tailles tronquees)");
	check(zero_alloc_ok(), "malloc((size_t)-0.5) soit malloc(0) : comportement de malloc(0)");
	(void)d_zero;
	check(still_works(), "malloc fonctionne apres ces appels de types bizarres");
}

#if CFG_CHECK_ERRNO
static void	test_errno(void)
{
	volatile size_t	n = SIZE_MAX;
	void			*p = malloc(20);

	errno = 0;
	check(malloc(n) == NULL && errno == ENOMEM, "malloc(SIZE_MAX) : NULL et errno == ENOMEM");
	errno = 0;
	check(realloc(p, n) == NULL && errno == ENOMEM, "realloc(p, SIZE_MAX) : NULL et errno == ENOMEM");
	free(p);
}
#endif

static void	test_realloc_basics(void)
{
	unsigned char	*p;
	void			*r;
	t_bad			bad = {0, 0, 0, 0};

	for (size_t i = 0; i < SIZES_COUNT; i++)
	{
		p = realloc(NULL, g_sizes[i]);
		note(&bad, p != NULL && is_aligned(p), g_sizes[i]);
		if (p)
		{
			fill(p, g_sizes[i], 5);
			note(&bad, verify(p, g_sizes[i], 5), g_sizes[i]);
		}
		free(p);
	}
	report(&bad, "realloc(NULL, n) se comporte comme malloc(n) (toutes les tailles de bornes)");
	r = realloc(NULL, 0);
	check(r == NULL || is_aligned(r), "realloc(NULL, 0) : comme malloc(0)");
	free(r);
	p = malloc(30);
	check(realloc(p, 0) == NULL, "realloc(p, 0) libere p et renvoie NULL (comme la glibc)");
	check(still_works(), "malloc fonctionne apres realloc(p, 0)");
	p = malloc(60);
	fill(p, 60, 9);
	r = realloc(p, 60);
	check(r != NULL && verify(r, 60, 9), "realloc a la meme taille : non NULL, donnees conservees");
	free(r);
}

static void	test_realloc_matrix(void)
{
	static const size_t	rs[] = {1, 15, 16, 17, 127, 128, 129, 1023, 1024,
		1025, 4031, 4032, 4033, 4096, 8129, 100000, 1000000};
	t_bad				bad = {0, 0, 0, 0};

	for (size_t a = 0; a < sizeof(rs) / sizeof(rs[0]); a++)
	{
		for (size_t b = 0; b < sizeof(rs) / sizeof(rs[0]); b++)
		{
			unsigned char	*p = malloc(rs[a]);
			unsigned char	*q;
			size_t			keep = rs[a] < rs[b] ? rs[a] : rs[b];
			int				ok;

			if (!p)
			{
				note_pair(&bad, 0, rs[a], rs[b]);
				continue ;
			}
			fill(p, rs[a], 1);
			q = realloc(p, rs[b]);
			ok = q != NULL && is_aligned(q) && verify(q, keep, 1);
			if (ok)
			{
				fill(q, rs[b], 2);
				ok = verify(q, rs[b], 2);
			}
			note_pair(&bad, ok, rs[a], rs[b]);
			free(q ? q : p);
		}
	}
	report(&bad, "realloc : toutes les paires de tailles (17 x 17), donnees conservees et zone entiere utilisable");
}

static void	test_realloc_chains(void)
{
	unsigned char	*p = malloc(1);
	unsigned char	*q;
	t_bad			bad = {0, 0, 0, 0};

	if (!p)
		return (check(0, "realloc : chaine d'agrandissement (malloc(1) a echoue)"));
	p[0] = pat(3, 0);
	for (size_t n = 2; n <= 3000; n++)
	{
		q = realloc(p, n);
		if (!q)
		{
			note(&bad, 0, n);
			break ;
		}
		p = q;
		note(&bad, verify(p, n - 1, 3) && is_aligned(p), n);
		p[n - 1] = pat(3, n - 1);
	}
	report(&bad, "realloc : agrandir de 1 octet a chaque fois (1 a 3000), donnees conservees");
	bad = (t_bad){0, 0, 0, 0};
	for (size_t n = 2999; n >= 1 && !bad.failed; n--)
	{
		q = realloc(p, n);
		if (!q)
		{
			note(&bad, 0, n);
			break ;
		}
		p = q;
		note(&bad, verify(p, n, 3), n);
	}
	report(&bad, "realloc : reduire de 1 octet a chaque fois (3000 a 1), donnees conservees");
	free(p);
	p = malloc(1);
	fill(p, 1, 4);
	bad = (t_bad){0, 0, 0, 0};
	for (size_t n = 2, old = 1; n <= ((size_t)16 << 20) && !bad.failed; old = n, n *= 2)
	{
		q = realloc(p, n);
		if (!q)
		{
			note(&bad, 0, n);
			break ;
		}
		p = q;
		note(&bad, verify(p, old, 4) && is_aligned(p), n);
		fill(p, n, 4);
	}
	report(&bad, "realloc : doublements successifs de 1 octet a 16 Mo, donnees conservees");
	free(p);
}

static void	test_realloc_failure(void)
{
	static const size_t	rs[] = {20, 500, 5000, 100000};
	t_bad				bad = {0, 0, 0, 0};
	volatile int		i_neg = -1;

	for (size_t i = 0; i < sizeof(rs) / sizeof(rs[0]); i++)
	{
		volatile size_t	huge = SIZE_MAX;
		volatile size_t	big = (size_t)1 << 62;
		unsigned char	*p = malloc(rs[i]);
		unsigned char	*q;

		if (!p)
		{
			note(&bad, 0, rs[i]);
			continue ;
		}
		fill(p, rs[i], 6);
		note(&bad, realloc(p, huge) == NULL, rs[i]);
		note(&bad, realloc(p, big) == NULL, rs[i]);
		note(&bad, realloc(p, i_neg) == NULL, rs[i]);
		note(&bad, verify(p, rs[i], 6), rs[i]);
		q = realloc(p, rs[i] + 1);
		note(&bad, q != NULL && verify(q, rs[i], 6), rs[i]);
		free(q ? q : p);
	}
	report(&bad, "realloc impossible (SIZE_MAX, 2^62, -1) : NULL, ancien bloc intact et reutilisable");
	{
		volatile size_t	huge = SIZE_MAX;

		check(realloc(NULL, huge) == NULL, "realloc(NULL, SIZE_MAX) renvoie NULL");
	}
	check(still_works(), "malloc fonctionne apres ces echecs de realloc");
}

/* ------------- ordres de liberation ------------- */

#define ORDER_N 500

static size_t	mix_size(size_t i)
{
	return g_sizes[i % MIX_COUNT];
}

static void	order_build(int mode, size_t *idx)
{
	size_t	k = 0;
	size_t	j;
	size_t	tmp;

	if (mode == 0)
		for (size_t i = 0; i < ORDER_N; i++)
			idx[k++] = i;
	else if (mode == 1)
		for (size_t i = ORDER_N; i-- > 0;)
			idx[k++] = i;
	else if (mode == 2)
	{
		for (size_t i = 0; i < ORDER_N; i += 2)
			idx[k++] = i;
		for (size_t i = 1; i < ORDER_N; i += 2)
			idx[k++] = i;
	}
	else
	{
		for (size_t i = 0; i < ORDER_N; i++)
			idx[i] = i;
		for (size_t i = ORDER_N - 1; i > 0; i--)
		{
			j = next_rand() % (i + 1);
			tmp = idx[i];
			idx[i] = idx[j];
			idx[j] = tmp;
		}
	}
}

static void	run_order(int mode, const char *name)
{
	static size_t	idx[ORDER_N];
	static void		*extra[150];
	t_bad			bad = {0, 0, 0, 0};

	for (size_t i = 0; i < ORDER_N; i++)
	{
		g_ptrs[i] = malloc(mix_size(i));
		note(&bad, g_ptrs[i] != NULL && is_aligned(g_ptrs[i]), mix_size(i));
		if (g_ptrs[i])
			fill(g_ptrs[i], mix_size(i), (unsigned char)(i + 1));
	}
	order_build(mode, idx);
	for (size_t k = 0; k < ORDER_N / 2; k++)
	{
		size_t	i = idx[k];

		note(&bad, g_ptrs[i] && verify(g_ptrs[i], mix_size(i), (unsigned char)(i + 1)), mix_size(i));
		free(g_ptrs[i]);
		g_ptrs[i] = NULL;
	}
	for (size_t e = 0; e < 150; e++)
	{
		extra[e] = malloc(mix_size(e + 7));
		note(&bad, extra[e] != NULL, mix_size(e + 7));
		if (extra[e])
			fill(extra[e], mix_size(e + 7), (unsigned char)(200 + e));
	}
	for (size_t i = 0; i < ORDER_N; i++)
		if (g_ptrs[i])
			note(&bad, verify(g_ptrs[i], mix_size(i), (unsigned char)(i + 1)), mix_size(i));
	for (size_t e = 0; e < 150; e++)
		note(&bad, extra[e] && verify(extra[e], mix_size(e + 7), (unsigned char)(200 + e)), mix_size(e + 7));
	for (size_t i = 0; i < ORDER_N; i++)
		free(g_ptrs[i]);
	for (size_t e = 0; e < 150; e++)
		free(extra[e]);
	report(&bad, name);
}

static void	test_orders(void)
{
	run_order(0, "500 blocs : liberation dans l'ordre, puis reallocation sans corruption");
	run_order(1, "500 blocs : liberation en ordre inverse, puis reallocation sans corruption");
	run_order(2, "500 blocs : pairs puis impairs, puis reallocation sans corruption");
	run_order(3, "500 blocs : liberation melangee (aleatoire), puis reallocation sans corruption");
	check(still_works(), "malloc fonctionne apres ces cycles");
}

static void	test_many_small(void)
{
	t_bad	bad = {0, 0, 0, 0};

	for (size_t i = 0; i < MAX_PTRS; i++)
	{
		g_lens[i] = 1 + i % 32;
		g_ptrs[i] = malloc(g_lens[i]);
		note(&bad, g_ptrs[i] != NULL && is_aligned(g_ptrs[i]), g_lens[i]);
		if (g_ptrs[i])
			fill(g_ptrs[i], g_lens[i], (unsigned char)i);
	}
	for (size_t i = 0; i < MAX_PTRS; i++)
		note(&bad, g_ptrs[i] != NULL && verify(g_ptrs[i], g_lens[i], (unsigned char)i), g_lens[i]);
	report(&bad, "20000 malloc de 1 a 32 octets vivants : tous distincts et intacts");
	for (size_t i = 0; i < MAX_PTRS; i++)
		free(g_ptrs[i]);
	check(still_works(), "malloc fonctionne apres 20000 free");
}

static int	limit_is_effective(void)
{
	struct rlimit	rl;

	return (getrlimit(RLIMIT_AS, &rl) == 0 && rl.rlim_cur != RLIM_INFINITY
		&& rl.rlim_cur < (rlim_t)2500000000UL);
}

static void	test_big_blocks(void)
{
	unsigned char	*p = malloc((size_t)50 << 20);
	unsigned char	*q;
	t_bad			bad = {0, 0, 0, 0};
	size_t			old = (size_t)50 << 20;

	if (!p)
		return (check(0, "bloc de 50 Mo : malloc"));
	for (size_t i = 0; i < old; i += 4096)
		p[i] = pat(8, i);
	p[old - 1] = 0x5C;
	q = realloc(p, (size_t)100 << 20);
	check(q != NULL, "realloc de 50 Mo a 100 Mo");
	if (!q)
		return (free(p));
	for (size_t i = 0; i < old; i += 4096)
		note(&bad, q[i] == pat(8, i), i);
	note(&bad, q[old - 1] == 0x5C, old - 1);
	report(&bad, "realloc 50 Mo -> 100 Mo : les octets echantillonnes sont conserves");
	q[((size_t)100 << 20) - 1] = 1;
	free(q);
	check(still_works(), "malloc fonctionne apres les gros blocs");
}

static void	test_large_cycles(void)
{
	unsigned char	*p;
	int				ok = 1;

	if (!limit_is_effective())
		put_str("[INFO] pas de ulimit -v < 2,5 Go : un leak LARGE ne peut pas etre detecte ici\n");
	for (int i = 0; i < 3000; i++)
	{
		p = malloc(1000000);
		if (!p)
		{
			ok = 0;
			break ;
		}
		p[0] = 1;
		p[999999] = 2;
		free(p);
	}
	check(ok, "3000 cycles malloc/free de 1 Mo (un leak epuise l'espace sous ulimit -v 1000000)");
}

/* ------------- test aleatoire ------------- */

static size_t	random_size(void)
{
	static const size_t	edges[] = {1, CFG_TINY_MAX, CFG_TINY_MAX + 1,
		CFG_SMALL_MAX, CFG_SMALL_MAX + 1, 4031, 4032, 4033, 4096};
	uint64_t			r = next_rand();

	if (r % 8 == 0)
		return edges[(r >> 20) % (sizeof(edges) / sizeof(edges[0]))];
	if (r % 3 == 0)
		return (r >> 20) % CFG_TINY_MAX + 1;
	if (r % 3 == 1)
		return (r >> 20) % (CFG_SMALL_MAX - CFG_TINY_MAX) + CFG_TINY_MAX + 1;
	return (r >> 20) % 200000 + CFG_SMALL_MAX + 1;
}

static char	expected_section(size_t n)
{
	if (n <= CFG_TINY_MAX)
		return 'T';
	return (n <= CFG_SMALL_MAX ? 'S' : 'L');
}

static int	has_overlap(const t_slot *slots, int count)
{
	for (int i = 0; i < count; i++)
		for (int j = i + 1; j < count; j++)
			if (slots[i].ptr && slots[j].ptr
				&& (uintptr_t)slots[i].ptr < (uintptr_t)slots[j].ptr + slots[j].size
				&& (uintptr_t)slots[j].ptr < (uintptr_t)slots[i].ptr + slots[i].size)
				return 1;
	return 0;
}

#ifndef GLIBC_MODE
static char	g_why[256];
static int	show_matches(const t_slot *slots, int count);
#endif

#define SLOTS 64
#define STRESS_ROUNDS 20000

static void	stress_once(uint64_t seed, int *ok, int *intact, int *aligned,
				int *overlap, int *shown)
{
	t_slot			slots[SLOTS];
	t_slot			*s;
	unsigned char	*np;
	size_t			n;

	g_seed = seed;
	memset(slots, 0, sizeof(slots));
	for (int round = 0; round < STRESS_ROUNDS; round++)
	{
		s = &slots[next_rand() % SLOTS];
		n = random_size();
		if (!s->ptr)
		{
			np = malloc(n);
			if (!np)
			{
				*ok = 0;
				continue ;
			}
			s->ptr = np;
			s->size = n;
			s->tag = (unsigned char)(round % 250 + 1);
			s->section = expected_section(n);
			*aligned &= is_aligned(np);
			fill(np, n, s->tag);
		}
		else if (next_rand() % 2)
		{
			*intact &= verify(s->ptr, s->size, s->tag);
			free(s->ptr);
			s->ptr = NULL;
		}
		else
		{
			size_t	keep = n < s->size ? n : s->size;

			np = realloc(s->ptr, n);
			if (!np)
			{
				*ok = 0;
				continue ;
			}
			*intact &= verify(np, keep, s->tag);
			*aligned &= is_aligned(np);
			if (np != s->ptr)
				s->section = expected_section(n);
			s->ptr = np;
			s->size = n;
			fill(np, n, s->tag);
		}
		if (round % 250 == 0)
		{
			*overlap |= has_overlap(slots, SLOTS);
#ifndef GLIBC_MODE
			if (!show_matches(slots, SLOTS) && *shown)
			{
				*shown = 0;
				put_str("  premier ecart au tour ");
				put_num((size_t)round);
				put_str(" : ");
				put_str(g_why);
				put_str("\n");
			}
#else
			(void)shown;
#endif
		}
	}
	for (int i = 0; i < SLOTS; i++)
	{
		if (slots[i].ptr)
			*intact &= verify(slots[i].ptr, slots[i].size, slots[i].tag);
		free(slots[i].ptr);
	}
}

static void	test_stress(void)
{
	static const uint64_t	seeds[] = {88172645463325252ULL, 1234567ULL, 987654321987ULL};
	int						ok = 1, intact = 1, aligned = 1, overlap = 0, shown = 1;

	for (size_t i = 0; i < sizeof(seeds) / sizeof(seeds[0]); i++)
		stress_once(seeds[i], &ok, &intact, &aligned, &overlap, &shown);
	check(ok, "stress (3 graines x 20000 operations) : aucun malloc/realloc n'echoue");
	check(intact, "stress : contenu intact a chaque free / realloc");
	check(aligned, "stress : tous les pointeurs alignes sur 16");
	check(!overlap, "stress : aucune allocation vivante ne se chevauche");
#ifndef GLIBC_MODE
	check(shown, "stress : show_alloc_mem correspond aux allocations vivantes (toutes les 250 operations)");
#endif
	check(still_works(), "stress : malloc fonctionne apres le test");
}

/* ================== PARTIE B : specifique a ton projet ================== */

#ifndef GLIBC_MODE

#define OUT_MAX (1 << 17)
#define TMP_FILE "/tmp/test_malloc_show.txt"

void	show_alloc_mem(void);

typedef struct s_stats
{
	size_t	total;
	size_t	blocks;
	size_t	sum;
	int		has_total;
	int		sorted;
	int		coherent;
}	t_stats;

static char		g_out[OUT_MAX];
static char		g_prev[OUT_MAX];
static t_stats	g_base;
static int		g_global;

static void	capture(void)
{
	int		saved = dup(1);
	int		fd = open(TMP_FILE, O_RDWR | O_CREAT | O_TRUNC, 0600);
	ssize_t	len = 0;

	g_out[0] = '\0';
	if (saved < 0 || fd < 0)
		return ;
	dup2(fd, 1);
	show_alloc_mem();
	dup2(saved, 1);
	close(saved);
	lseek(fd, 0, SEEK_SET);
	len = read(fd, g_out, OUT_MAX - 1);
	if (len < 0)
		len = 0;
	g_out[len] = '\0';
	close(fd);
	unlink(TMP_FILE);
}

static const char	*skip(const char *s, const char *lit)
{
	size_t	n = strlen(lit);

	return (strncmp(s, lit, n) == 0 ? s + n : NULL);
}

static int	hex_value(char c)
{
	if (c >= '0' && c <= '9')
		return c - '0';
	if (c >= 'A' && c <= 'F')
		return c - 'A' + 10;
	if (c >= 'a' && c <= 'f')
		return c - 'a' + 10;
	return -1;
}

static const char	*parse_hex(const char *s, uintptr_t *out)
{
	int	digit;

	if (s[0] != '0' || s[1] != 'x' || hex_value(s[2]) < 0)
		return NULL;
	s += 2;
	*out = 0;
	while ((digit = hex_value(*s)) >= 0)
	{
		*out = *out * 16 + (uintptr_t)digit;
		s++;
	}
	return s;
}

static const char	*parse_num(const char *s, size_t *out)
{
	if (*s < '0' || *s > '9')
		return NULL;
	*out = 0;
	while (*s >= '0' && *s <= '9')
		*out = *out * 10 + (size_t)(*s++ - '0');
	return s;
}

static const char	*next_line(const char *line)
{
	const char	*nl = strchr(line, '\n');

	return (nl ? nl + 1 : line + strlen(line));
}

static int	is_header(const char *line)
{
	return (!strncmp(line, "TINY", 4) || !strncmp(line, "SMALL", 5)
		|| !strncmp(line, "LARGE", 5));
}

static void	parse_block(const char *s, t_stats *st, uintptr_t *last)
{
	uintptr_t	start = 0;
	uintptr_t	end = 0;
	size_t		n = 0;

	s = parse_hex(s, &start);
	s = s ? skip(s, " - ") : NULL;
	s = s ? parse_hex(s, &end) : NULL;
	s = s ? skip(s, " : ") : NULL;
	s = s ? parse_num(s, &n) : NULL;
	s = s ? skip(s, " bytes") : NULL;
	if (!s || end - start != n)
	{
		st->coherent = 0;
		return ;
	}
	if (start <= *last)
		st->sorted = 0;
	*last = start;
	st->blocks++;
	st->sum += n;
}

static t_stats	analyze(void)
{
	t_stats		st = {0, 0, 0, 0, 1, 1};
	const char	*line = g_out;
	char		cat = 0;
	uintptr_t	last = 0;

	while (*line)
	{
		if (is_header(line))
		{
			if (cat != line[0])
			{
				cat = line[0];
				last = 0;
			}
		}
		else if (!strncmp(line, "0x", 2))
			parse_block(line, &st, &last);
		else if (!strncmp(line, "Total : ", 8))
			st.has_total = parse_num(line + 8, &st.total) != NULL;
		line = next_line(line);
	}
	return st;
}

static t_stats	snapshot(void)
{
	capture();
	return analyze();
}

/* Etat attendu par rapport a l'etat initial : `blocks` lignes de plus, `bytes` octets de plus. */
static int	state_is(size_t blocks, size_t bytes)
{
	t_stats	st = snapshot();

	return (st.has_total && st.coherent && st.sorted && st.sum == st.total
		&& st.blocks == g_base.blocks + blocks
		&& st.total == g_base.total + bytes);
}

static char	*fmt_str(char *dst, const char *s)
{
	while (*s)
		*dst++ = *s++;
	return dst;
}

static char	*fmt_hex(char *dst, uintptr_t v)
{
	char	tmp[17];
	int		i = 0;

	do {
		tmp[i++] = "0123456789ABCDEF"[v % 16];
		v /= 16;
	} while (v);
	dst = fmt_str(dst, "0x");
	while (i)
		*dst++ = tmp[--i];
	return dst;
}

static char	*fmt_dec(char *dst, size_t n)
{
	char	tmp[21];
	int		i = 0;

	do {
		tmp[i++] = (char)('0' + n % 10);
		n /= 10;
	} while (n);
	while (i)
		*dst++ = tmp[--i];
	return dst;
}

static char	section_of(const char *pos)
{
	const char	*line = g_out;
	char		cat = 0;

	while (*line && line < pos)
	{
		if (is_header(line))
			cat = line[0];
		line = next_line(line);
	}
	return cat;
}

/* Cherche la ligne exacte "0xDEBUT - 0xFIN : n bytes" dans la derniere capture,
** dans la section `cat` ('T', 'S' ou 'L'). */
static int	has_block(const void *p, size_t n, char cat)
{
	char		expected[100];
	char		*d;
	const char	*pos;

	if (!p)
		return 0;
	d = fmt_hex(expected, (uintptr_t)p);
	d = fmt_str(d, " - ");
	d = fmt_hex(d, (uintptr_t)p + n);
	d = fmt_str(d, " : ");
	d = fmt_dec(d, n);
	d = fmt_str(d, " bytes");
	*d = '\0';
	pos = strstr(g_out, expected);
	while (pos && pos != g_out && pos[-1] != '\n')
		pos = strstr(pos + 1, expected);
	return (pos != NULL && section_of(pos) == cat);
}

static void	why(const char *msg, size_t expected, size_t got)
{
	char	*d = fmt_str(g_why, msg);

	d = fmt_str(d, " : attendu ");
	d = fmt_dec(d, expected);
	d = fmt_str(d, ", obtenu ");
	d = fmt_dec(d, got);
	*d = '\0';
}

static void	why_block(const t_slot *slot)
{
	char	*d = fmt_str(g_why, "le bloc de ");

	d = fmt_dec(d, slot->size);
	d = fmt_str(d, " octets est absent de show_alloc_mem ou dans la mauvaise section (attendue : ");
	d = fmt_str(d, slot->section == 'T' ? "TINY" : slot->section == 'S' ? "SMALL" : "LARGE");
	d = fmt_str(d, ")");
	*d = '\0';
}

/* Compare show_alloc_mem aux allocations vivantes ; g_why dit pourquoi si ca differe. */
static int	show_matches(const t_slot *slots, int count)
{
	size_t	live = 0;
	size_t	bytes = 0;
	t_stats	st;

	for (int i = 0; i < count; i++)
	{
		if (!slots[i].ptr)
			continue ;
		live++;
		bytes += slots[i].size;
	}
	st = snapshot();
	if (!st.has_total)
		return (fmt_str(g_why, "ligne \"Total : N bytes\" absente ou illisible")[0] = '\0', 0);
	if (!st.coherent)
		return (fmt_str(g_why, "une ligne de bloc est mal formee, ou fin != debut + taille")[0] = '\0', 0);
	if (!st.sorted)
		return (fmt_str(g_why, "adresses non croissantes dans une categorie")[0] = '\0', 0);
	if (st.sum != st.total)
		return (why("Total different de la somme des lignes", st.sum, st.total), 0);
	if (st.blocks != g_base.blocks + live)
		return (why("nombre de lignes de blocs", g_base.blocks + live, st.blocks), 0);
	if (st.total != g_base.total + bytes)
		return (why("Total en octets", g_base.total + bytes, st.total), 0);
	for (int i = 0; i < count; i++)
		if (slots[i].ptr && !has_block(slots[i].ptr, slots[i].size, slots[i].section))
			return (why_block(&slots[i]), 0);
	return 1;
}

/* ---------- show_alloc_mem ---------- */

static void	test_show_format(void)
{
	void	*a = malloc(10);
	void	*b = malloc(3000);

	check(g_base.has_total && g_base.coherent && g_base.sorted && g_base.sum == g_base.total,
		"etat initial : sortie bien formee, ligne Total presente et coherente (fin de plage exclusive)");
	capture();
	strcpy(g_prev, g_out);
	capture();
	check(strcmp(g_prev, g_out) == 0 && g_out[0] != '\0',
		"deux appels successifs donnent exactement la meme sortie (aucun effet de bord)");
	check(strstr(g_out, "Total : ") != NULL, "la sortie va bien sur la sortie standard (fd 1)");
	free(a);
	free(b);
}

static int	show_one(size_t n)
{
	void	*p = malloc(n);
	int		ok;

	if (!p)
		return 0;
	ok = state_is(1, n) && has_block(p, n, expected_section(n));
	free(p);
	return ok && state_is(0, 0);
}

static void	test_show_sizes(void)
{
	t_bad	bad = {0, 0, 0, 0};
	size_t	cfg[] = {CFG_TINY_MAX - 1, CFG_TINY_MAX, CFG_TINY_MAX + 1,
		CFG_SMALL_MAX - 1, CFG_SMALL_MAX, CFG_SMALL_MAX + 1};

	for (size_t i = 0; i < SIZES_COUNT; i++)
		note(&bad, show_one(g_sizes[i]), g_sizes[i]);
	report(&bad, "show_alloc_mem : pour chaque taille de bornes, bonne section, ligne exacte, Total, et retour a l'etat initial apres free");
	bad = (t_bad){0, 0, 0, 0};
	for (size_t i = 0; i < sizeof(cfg) / sizeof(cfg[0]); i++)
		note(&bad, show_one(cfg[i]), cfg[i]);
	report(&bad, "show_alloc_mem : seuils CFG_TINY_MAX / CFG_SMALL_MAX (+/- 1) dans la bonne categorie");
}

static void	test_show_order(void)
{
	static void	*p[400];
	size_t		bytes = 0;
	size_t		live = 0;
	int			ok = 1;

	for (int i = 0; i < 400; i++)
	{
		size_t	n = (i % 3 == 0) ? 20 : (i % 3 == 1) ? 500 : 5000 + (size_t)i;

		p[i] = malloc(n);
		if (!p[i])
			ok = 0;
		else
		{
			bytes += n;
			live++;
		}
	}
	check(ok && state_is(live, bytes),
		"400 allocations (plusieurs heaps par categorie) : adresses croissantes, Total juste");
	for (int i = 0; i < 400; i += 2)
	{
		size_t	n = (i % 3 == 0) ? 20 : (i % 3 == 1) ? 500 : 5000 + (size_t)i;

		free(p[i]);
		p[i] = NULL;
		bytes -= n;
		live--;
	}
	check(state_is(live, bytes), "un bloc sur deux libere : lignes et Total mis a jour, ordre conserve");
	for (int i = 0; i < 400; i++)
		free(p[i]);
	check(state_is(0, 0), "400 allocations liberees : retour a l'etat initial (aucun leak)");
}

static void	test_zero_project(void)
{
#if CFG_ZERO_RETURNS_NULL
	check(malloc(0) == NULL, "malloc(0) renvoie NULL (choix du projet)");
	check(state_is(0, 0), "malloc(0) n'ajoute rien a show_alloc_mem");
#else
	void	*p = malloc(0);

	check(p != NULL && is_aligned(p), "malloc(0) renvoie un pointeur valide (choix du projet)");
	free(p);
	check(state_is(0, 0), "malloc(0) puis free : etat initial");
#endif
}

static void	test_reuse(void)
{
	void	*t = malloc(20);
	void	*s = malloc(500);
	void	*t2;
	void	*s2;

	free(t);
	free(s);
	t2 = malloc(20);
	s2 = malloc(500);
	check(t != NULL && t2 == t, "TINY : free puis malloc de meme taille reutilise le bloc libere");
	check(s != NULL && s2 == s, "SMALL : free puis malloc de meme taille reutilise le bloc libere");
	free(t2);
	free(s2);
}

static void	test_realloc_in_place(void)
{
	void	*p = malloc(20);
	void	*q;

	check(p != NULL && state_is(1, 20), "realloc en place : depart TINY 20 octets");
#if CFG_SHRINK_IN_PLACE
	check(realloc(p, CFG_TINY_MAX) == p && state_is(1, CFG_TINY_MAX) && has_block(p, CFG_TINY_MAX, 'T'),
		"TINY : agrandir jusqu'a la capacite du bloc garde le meme pointeur, show_alloc_mem a jour");
	check(realloc(p, 1) == p && state_is(1, 1) && has_block(p, 1, 'T'),
		"TINY : reduire garde le meme pointeur, show_alloc_mem affiche la nouvelle taille");
#endif
	q = realloc(p, CFG_TINY_MAX + 1);
	check(q != NULL && q != p && state_is(1, CFG_TINY_MAX + 1) && has_block(q, CFG_TINY_MAX + 1, 'S'),
		"TINY -> SMALL : nouveau bloc, l'ancien disparait de show_alloc_mem");
	p = q;
#if CFG_SHRINK_IN_PLACE
	check(realloc(p, CFG_SMALL_MAX) == p && state_is(1, CFG_SMALL_MAX),
		"SMALL : agrandir jusqu'a la capacite du bloc garde le meme pointeur");
#endif
	q = realloc(p, CFG_SMALL_MAX + 1);
	check(q != NULL && q != p && state_is(1, CFG_SMALL_MAX + 1) && has_block(q, CFG_SMALL_MAX + 1, 'L'),
		"SMALL -> LARGE : nouvelle zone, l'ancien bloc disparait de show_alloc_mem");
	free(q);
	check(state_is(0, 0), "retour a l'etat initial");
	q = malloc(50000);
#if CFG_SHRINK_IN_PLACE
	check(q != NULL && realloc(q, 40000) == q && state_is(1, 40000) && has_block(q, 40000, 'L'),
		"LARGE : reduire garde la meme zone, show_alloc_mem affiche la nouvelle taille");
	check(realloc(q, 10) == q && state_is(1, 10) && has_block(q, 10, 'L'),
		"LARGE : reduire a 10 octets garde la zone (choix assume : memoire non rendue)");
#endif
	p = realloc(q, 10000000);
	check(p != NULL && state_is(1, 10000000), "LARGE : agrandir au-dela de la capacite fonctionne");
	free(p);
	check(state_is(0, 0), "LARGE : tout libere, aucun leak");
}

static void	test_show_realloc(void)
{
	static const size_t	sizes[] = {20, 50, 10, 500, 5000, 30, 128, 129, 1025, 1024, 1};
	void				*p = NULL;
	void				*prev;
	char				section = 0;
	t_bad				bad = {0, 0, 0, 0};

	for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++)
	{
		prev = p;
		p = i == 0 ? malloc(sizes[0]) : realloc(p, sizes[i]);
		if (!p)
		{
			note(&bad, 0, sizes[i]);
			break ;
		}
		if (p != prev)
			section = expected_section(sizes[i]);
		note(&bad, state_is(1, sizes[i]) && has_block(p, sizes[i], section), sizes[i]);
	}
	report(&bad, "suite de realloc : show_alloc_mem suit la taille demandee (la section ne change que si le bloc bouge)");
	free(p);
	check(state_is(0, 0), "suite de realloc : aucun bloc oublie apres le free final");
}

/* ---------- free / realloc de pointeurs invalides ---------- */

static void	free_garbage(void *victim, size_t n)
{
	uintptr_t	v;

	v = (uintptr_t)victim;
	free((void *)(v - 1));
	free((void *)(v - 8));
	free((void *)(v - 16));
	free((void *)(v - 32));
	free((void *)(v + 1));
	free((void *)(v + 8));
	free((void *)(v + 15));
	free((void *)(v + 16));
	free((void *)(v + 31));
	free((void *)(v + 32));
	free((void *)(v + n / 2));
	free((void *)(v + n - 1));
	free((void *)(v + n));
}

static void	test_invalid_free(void)
{
	static const size_t	n[3] = {20, 500, 50000};
	unsigned char		*v[3];
	unsigned char		*page;
	unsigned char		*region;
	int					local = 0;
	int					ok = 1;

	for (int i = 0; i < 3; i++)
	{
		v[i] = malloc(n[i]);
		if (!v[i])
			return (check(0, "free invalide : malloc des victimes"));
		fill(v[i], n[i], (unsigned char)(10 + i));
	}
	page = mmap(NULL, 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	region = mmap(NULL, 1 << 20, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	for (int i = 0; i < 3; i++)
		free_garbage(v[i], n[i]);
	free(&local);
	free(&g_global);
	free((void *)"chaine litterale");
	free((void *)1);
	free((void *)8);
	free((void *)0x1000);
	free((void *)(uintptr_t)-1);
	free(&ok);
	if (page != MAP_FAILED)
	{
		free(page);
		free(page + 16);
		page[0] = 1;
		page[4095] = 2;
	}
	if (region != MAP_FAILED)
	{
		free(region);
		free(region + 4096);
		region[0] = 1;
		region[(1 << 20) - 1] = 2;
	}
	check(state_is(3, n[0] + n[1] + n[2]),
		"free de pointeurs invalides (pile, globale, litterale, 1, -1, milieu et en-tete de bloc, zone mmap etrangere) : show_alloc_mem inchange");
	check(has_block(v[0], n[0], 'T') && has_block(v[1], n[1], 'S') && has_block(v[2], n[2], 'L'),
		"les 3 blocs vivants sont toujours listes dans leur section");
	check(verify(v[0], n[0], 10) && verify(v[1], n[1], 11) && verify(v[2], n[2], 12),
		"les 3 blocs vivants gardent leur contenu");
	check(page != MAP_FAILED && region != MAP_FAILED,
		"les zones mmap etrangeres sont toujours accessibles (pas de munmap abusif)");
	if (page != MAP_FAILED)
		munmap(page, 4096);
	if (region != MAP_FAILED)
		munmap(region, 1 << 20);
	for (int i = 0; i < 3; i++)
		free(v[i]);
	check(state_is(0, 0), "free valides apres les invalides : retour a l'etat initial");
}

static void	test_double_free(void)
{
	static const size_t	sizes[3] = {20, 500, 50000};
	t_bad				bad = {0, 0, 0, 0};

	for (int i = 0; i < 3; i++)
	{
		unsigned char	*p = malloc(sizes[i]);
		unsigned char	*q1;
		unsigned char	*q2;

		if (!p)
		{
			note(&bad, 0, sizes[i]);
			continue ;
		}
		free(p);
		free(p);
		free(p);
		note(&bad, state_is(0, 0), sizes[i]);
		q1 = malloc(sizes[i]);
		q2 = malloc(sizes[i]);
		note(&bad, q1 && q2 && q1 != q2, sizes[i]);
		if (q1 && q2)
		{
			fill(q1, sizes[i], 1);
			fill(q2, sizes[i], 2);
			note(&bad, verify(q1, sizes[i], 1) && verify(q2, sizes[i], 2), sizes[i]);
		}
		free(q1);
		free(q2);
		note(&bad, state_is(0, 0), sizes[i]);
	}
	report(&bad, "triple free : ignore, aucun bloc n'est donne deux fois ensuite, retour a l'etat initial");
}

static int	realloc_rejects(void *ptr)
{
	return (realloc(ptr, 10) == NULL && realloc(ptr, 0) == NULL
		&& realloc(ptr, 100000) == NULL);
}

static void	test_invalid_realloc(void)
{
	static const size_t	n[3] = {20, 500, 50000};
	unsigned char		*v[3];
	unsigned char		*dead[3];
	int					local = 0;
	int					ok = 1;

	for (int i = 0; i < 3; i++)
	{
		v[i] = malloc(n[i]);
		dead[i] = malloc(n[i]);
		if (!v[i] || !dead[i])
			return (check(0, "realloc invalide : malloc des victimes"));
		fill(v[i], n[i], (unsigned char)(20 + i));
		free(dead[i]);
	}
	for (int i = 0; i < 3; i++)
	{
		ok &= realloc_rejects(v[i] + 1);
		ok &= realloc_rejects(v[i] + 16);
		ok &= realloc_rejects(v[i] - 8);
		ok &= realloc_rejects(v[i] + n[i] / 2);
		ok &= realloc_rejects(dead[i]);
	}
	ok &= realloc_rejects(&local);
	ok &= realloc_rejects(&g_global);
	ok &= realloc_rejects((void *)1);
	ok &= realloc_rejects((void *)(uintptr_t)-1);
	check(ok, "realloc de pointeurs invalides ou deja liberes (toutes tailles, y compris 0) : NULL, sans crash");
	check(state_is(3, n[0] + n[1] + n[2]),
		"realloc invalide : show_alloc_mem inchange (rien libere par erreur)");
	check(verify(v[0], n[0], 20) && verify(v[1], n[1], 21) && verify(v[2], n[2], 22),
		"realloc invalide : les blocs vivants gardent leur contenu");
	for (int i = 0; i < 3; i++)
		free(v[i]);
	check(state_is(0, 0), "retour a l'etat initial");
}

/* ---------- fuites ---------- */

static void	test_leaks(void)
{
	t_bad	bad = {0, 0, 0, 0};
	void	*p;

	if (!limit_is_effective())
		put_str("[INFO] pas de ulimit -v < 2,5 Go : seul le Total de show_alloc_mem detecte un leak\n");
	for (int i = 0; i < 2000; i++)
	{
		p = malloc(1000000);
		if (!p)
		{
			note(&bad, 0, 1000000);
			break ;
		}
		free(p);
	}
	note(&bad, state_is(0, 0), 1000000);
	report(&bad, "2000 cycles malloc/free de 1 Mo : aucun LARGE oublie");
	bad = (t_bad){0, 0, 0, 0};
	for (size_t i = 0; i < 5000; i++)
	{
		size_t	n = mix_size(i);

		if (n > 100000)
			n = 100000;
		p = malloc(n);
		note(&bad, p != NULL, n);
		free(p);
		if (i % 500 == 499)
			note(&bad, state_is(0, 0), n);
	}
	report(&bad, "5000 cycles malloc/free de tailles variees : Total revenu a l'etat initial");
}

static void	demo(void)
{
	void	*a = malloc(42);
	void	*b = malloc(84);
	void	*c = malloc(3725);
	void	*d = malloc(48847);

	show_alloc_mem();
	free(a);
	free(b);
	free(c);
	free(d);
}

#endif /* GLIBC_MODE */

/* ============================== Lanceur ============================== */

static void	run(const char *title, t_test fn)
{
	pid_t	pid;
	int		status;
	int		bad = 0;

	if (g_filter && !strstr(title, g_filter))
		return ;
	if (g_list_only)
		return (put_str(title), put_str("\n"));
	put_str("\n== ");
	put_str(title);
	put_str(" ==\n");
	pid = fork();
	if (pid < 0)
		return (check(0, "fork impossible"));
	if (pid == 0)
	{
		g_failed = 0;
		alarm(CFG_TIMEOUT_SEC);
#ifndef GLIBC_MODE
		g_base = snapshot();
#endif
		fn();
		_exit(g_failed > 255 ? 255 : g_failed);
	}
	waitpid(pid, &status, 0);
	if (WIFSIGNALED(status))
	{
		put_str("[CRASH] signal ");
		put_num((size_t)WTERMSIG(status));
		put_str(WTERMSIG(status) == SIGSEGV ? " (SIGSEGV : acces memoire invalide)\n"
			: WTERMSIG(status) == SIGALRM ? " (SIGALRM : boucle infinie ou trop lent)\n"
			: WTERMSIG(status) == SIGABRT ? " (SIGABRT : abort)\n"
			: "\n");
		bad = 1;
	}
	else
		bad = WEXITSTATUS(status) != 0;
	if (bad)
	{
		g_failed++;
		if (g_bad_count < 64)
			g_bad_titles[g_bad_count++] = title;
	}
}

int	main(int argc, char **argv)
{
	g_filter = argc > 1 ? argv[1] : NULL;
	if (g_filter && !strcmp(g_filter, "list"))
		g_list_only = 1;
#ifndef GLIBC_MODE
	if (g_filter && !strcmp(g_filter, "demo"))
		return (demo(), 0);
#endif
	if (g_list_only)
		g_filter = NULL;
	else
#ifndef GLIBC_MODE
		put_str("Mode : projet (parties A et B)\n");
#else
		put_str("Mode : glibc (partie A seule : validation des tests)\n");
#endif
	run("A1 malloc : tailles", test_sizes_each);
	run("A2 malloc : tailles vivantes ensemble", test_sizes_together);
	run("A3 malloc : 1 a 2100 octets, tous vivants", test_dense);
	run("A4 malloc(0) et free(NULL)", test_zero_and_free_null);
	run("A5 malloc : tailles absurdes", test_huge_sizes);
	run("A6 malloc : negatifs, decimaux, types bizarres", test_odd_types);
#if CFG_CHECK_ERRNO
	run("A7 errno apres echec", test_errno);
#endif
	run("A8 realloc : bases", test_realloc_basics);
	run("A9 realloc : toutes les paires de tailles", test_realloc_matrix);
	run("A10 realloc : chaines d'agrandissement et de reduction", test_realloc_chains);
	run("A11 realloc : echecs", test_realloc_failure);
	run("A12 free : ordres de liberation", test_orders);
	run("A13 malloc : 20000 petits blocs", test_many_small);
	run("A14 gros blocs", test_big_blocks);
	run("A15 cycles de gros blocs", test_large_cycles);
	run("A16 stress aleatoire", test_stress);
#ifndef GLIBC_MODE
	run("B1 show_alloc_mem : format", test_show_format);
	run("B2 show_alloc_mem : toutes les tailles", test_show_sizes);
	run("B3 show_alloc_mem : ordre des adresses", test_show_order);
	run("B4 malloc(0) : choix du projet", test_zero_project);
	run("B5 recyclage des blocs liberes", test_reuse);
	run("B6 realloc sur place et changement de categorie", test_realloc_in_place);
	run("B7 realloc : show_alloc_mem a jour", test_show_realloc);
	run("B8 free de pointeurs invalides", test_invalid_free);
	run("B9 double free", test_double_free);
	run("B10 realloc de pointeurs invalides", test_invalid_realloc);
	run("B11 fuites", test_leaks);
#endif
	if (g_list_only)
		return 0;
	if (!g_bad_count)
		return (put_str("\nTout est OK\n"), 0);
	put_str("\nECHEC : ");
	put_num((size_t)g_bad_count);
	put_str(" groupe(s) de tests en echec :\n");
	for (int i = 0; i < g_bad_count; i++)
	{
		put_str("  - ");
		put_str(g_bad_titles[i]);
		put_str("\n");
	}
	put_str("Detail : relance avec le titre (ex. ./test_malloc \"B8 \"), ou | grep -E 'FAIL|CRASH'\n");
	return 1;
}