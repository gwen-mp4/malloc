/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   test_malloc.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/21 12:19:27 by gwen              #+#    #+#             */
/*   Updated: 2026/12/26 11:15:18 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

/*
** test_malloc.c : tests de malloc et free (aucun realloc ici)
**
** A : contrat de malloc/free (valide aussi contre la glibc avec -DGLIBC_MODE)
** B : specifique au projet (show_alloc_mem, free invalide, recyclage, fuites)
**
** Compilation et options : voir test_common.h
**   cc -O0 -fno-builtin -Wall -Wextra -Werror test/test_malloc.c test/test_common.c \
**      -L. -lft_malloc -Wl,-rpath,'$ORIGIN' -o test_malloc
*/

#include "test_common.h"

/* ==================== PARTIE A : contrat malloc / free ==================== */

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
	volatile int			i_neg = -1;
	volatile int			i_min = INT_MIN;
	volatile short			s_neg = -1;
	volatile long			l_neg = -4096;
	volatile long long		ll_min = LLONG_MIN;
	volatile char			c = 'A';
	volatile unsigned char	uc = 255;
	volatile float			f = 2.75f;
	volatile double			d_zero = -0.5;
	static const double		decimals[] = {1.0, 1.9999, 3.99, 127.9, 128.5, 128.999,
		1024.5, 1025.1, 4095.99};
	t_bad					bad = {0, 0, 0, 0};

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

	errno = 0;
	check(malloc(n) == NULL && errno == ENOMEM, "malloc(SIZE_MAX) : NULL et errno == ENOMEM");
}
#endif

#define ORDER_N 500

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

/* ==================== PARTIE B : specifique au projet ==================== */

#ifndef GLIBC_MODE

static void	test_show_format(void)
{
	static char	prev[1 << 17];
	void		*a = malloc(10);
	void		*b = malloc(3000);

	check(g_base.has_total && g_base.coherent && g_base.sorted && g_base.sum == g_base.total,
		"etat initial : sortie bien formee, ligne Total presente et coherente (fin de plage exclusive)");
	capture();
	strncpy(prev, capture_text(), sizeof(prev) - 1);
	capture();
	check(strcmp(prev, capture_text()) == 0 && capture_text()[0] != '\0',
		"deux appels successifs donnent exactement la meme sortie (aucun effet de bord)");
	check(strstr(capture_text(), "Total : ") != NULL, "la sortie va bien sur la sortie standard (fd 1)");
	free(a);
	free(b);
#if CFG_CATEGORY_ORDER
	{
		void	*t = malloc(10);
		void	*l = malloc(50000);
		void	*m = malloc(500);
		t_stats	st = snapshot();
		const char	*out = capture_text();

		check(st.cats_ok && strstr(out, "TINY") && strstr(out, "SMALL") && strstr(out, "LARGE")
			&& strstr(out, "TINY") < strstr(out, "SMALL") && strstr(out, "SMALL") < strstr(out, "LARGE"),
			"sections affichees dans l'ordre TINY, SMALL, LARGE (comme l'exemple du sujet), quelles que soient les adresses");
		free(t);
		free(l);
		free(m);
	}
#endif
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

/* ---------- free de pointeurs invalides ---------- */

static void	free_garbage(void *victim, size_t n)
{
	char	*v = victim;

	free(v - 1);
	free(v - 8);
	free(v - 16);
	free(v - 32);
	free(v + 1);
	free(v + 8);
	free(v + 15);
	free(v + 16);
	free(v + 31);
	free(v + 32);
	free(v + n / 2);
	free(v + n - 1);
	free(v + n);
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

#endif /* GLIBC_MODE */

/* ================================== Lanceur ================================== */

int	main(int argc, char **argv)
{
	static const t_entry	tests[] = {
		{"A1 malloc : tailles", test_sizes_each},
		{"A2 malloc : tailles vivantes ensemble", test_sizes_together},
		{"A3 malloc : 1 a 2100 octets, tous vivants", test_dense},
		{"A4 malloc(0) et free(NULL)", test_zero_and_free_null},
		{"A5 malloc : tailles absurdes", test_huge_sizes},
		{"A6 malloc : negatifs, decimaux, types bizarres", test_odd_types},
#if CFG_CHECK_ERRNO
		{"A7 errno apres echec de malloc", test_errno},
#endif
		{"A8 free : ordres de liberation", test_orders},
		{"A9 malloc : 20000 petits blocs", test_many_small},
		{"A10 cycles de gros blocs", test_large_cycles},
#ifndef GLIBC_MODE
		{"B1 show_alloc_mem : format", test_show_format},
		{"B2 show_alloc_mem : toutes les tailles", test_show_sizes},
		{"B3 show_alloc_mem : ordre des adresses", test_show_order},
		{"B4 malloc(0) : choix du projet", test_zero_project},
		{"B5 recyclage des blocs liberes", test_reuse},
		{"B6 free de pointeurs invalides", test_invalid_free},
		{"B7 double free", test_double_free},
		{"B8 fuites", test_leaks},
#endif
	};

	return run_suite("malloc / free", tests, sizeof(tests) / sizeof(tests[0]), argc, argv);
}
