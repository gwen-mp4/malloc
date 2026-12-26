/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   test_realloc.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/26 11:16:59 by gwen              #+#    #+#             */
/*   Updated: 2026/12/26 11:17:03 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

/*
** test_realloc.c : tests de realloc
**
** A : contrat de realloc (valide aussi contre la glibc avec -DGLIBC_MODE)
** B : specifique au projet (realloc sur place, show_alloc_mem, pointeurs invalides)
**
** Compilation et options : voir test_common.h
**   cc -O0 -fno-builtin -Wall -Wextra -Werror test/test_realloc.c test/test_common.c \
**      -L. -lft_malloc -Wl,-rpath,'$ORIGIN' -o test_realloc
*/

#include "test_common.h"

/* ===================== PARTIE A : contrat de realloc ===================== */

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

#if CFG_CHECK_ERRNO
static void	test_errno(void)
{
	volatile size_t	n = SIZE_MAX;
	void			*p = malloc(20);

	errno = 0;
	check(realloc(p, n) == NULL && errno == ENOMEM, "realloc(p, SIZE_MAX) : NULL et errno == ENOMEM");
	free(p);
}
#endif

/* ================= PARTIE B : specifique au projet ================= */

#ifndef GLIBC_MODE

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

/* ---------- realloc de pointeurs invalides ---------- */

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

#endif /* GLIBC_MODE */

/* ================================== Lanceur ================================== */

int	main(int argc, char **argv)
{
	static const t_entry	tests[] = {
		{"A1 realloc : bases", test_realloc_basics},
		{"A2 realloc : toutes les paires de tailles", test_realloc_matrix},
		{"A3 realloc : chaines d'agrandissement et de reduction", test_realloc_chains},
		{"A4 realloc : echecs", test_realloc_failure},
#if CFG_CHECK_ERRNO
		{"A5 errno apres echec de realloc", test_errno},
#endif
#ifndef GLIBC_MODE
		{"B1 realloc sur place et changement de categorie", test_realloc_in_place},
		{"B2 realloc : show_alloc_mem a jour", test_show_realloc},
		{"B3 realloc de pointeurs invalides", test_invalid_realloc},
#endif
	};

	return run_suite("realloc", tests, sizeof(tests) / sizeof(tests[0]), argc, argv);
}
