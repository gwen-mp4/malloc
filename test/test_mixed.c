/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   test_mixed.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/26 11:17:23 by gwen              #+#    #+#             */
/*   Updated: 2026/12/26 11:17:28 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

/*
** test_mixed.c : tests qui utilisent malloc, realloc et free ensemble
**
** A : contrat (valide aussi contre la glibc avec -DGLIBC_MODE)
** B : specifique au projet (show_alloc_mem apres des suites d'operations, fuites)
**
** Compilation et options : voir test_common.h
**   cc -O0 -fno-builtin -Wall -Wextra -Werror test/test_mixed.c test/test_common.c \
**      -L. -lft_malloc -Wl,-rpath,'$ORIGIN' -o test_mixed
*/

#include "test_common.h"

/* ============== PARTIE A : malloc + realloc + free ensemble ============== */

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

#define MIX_N 300

/* Chaque bloc change de taille a sa maniere, avec des malloc/free intercales. */
static void	test_interleave(void)
{
	static unsigned char	*p[MIX_N];
	static size_t			n[MIX_N];
	static unsigned char	*extra[MIX_N];
	static size_t			extra_n[MIX_N];
	t_bad					bad = {0, 0, 0, 0};

	for (size_t i = 0; i < MIX_N; i++)
	{
		n[i] = mix_size(i);
		p[i] = malloc(n[i]);
		note(&bad, p[i] != NULL && is_aligned(p[i]), n[i]);
		if (p[i])
			fill(p[i], n[i], (unsigned char)(i + 1));
	}
	for (size_t i = 0; i < MIX_N && !bad.failed; i++)
	{
		size_t			m = (i % 4 == 0) ? 1 : (i % 4 == 1) ? n[i] * 2 + 1
			: (i % 4 == 2) ? n[i] / 2 + 1 : mix_size(i * 7 + 3);
		size_t			keep = m < n[i] ? m : n[i];
		unsigned char	*q = realloc(p[i], m);

		note_pair(&bad, q != NULL && verify(q, keep, (unsigned char)(i + 1)) && is_aligned(q), n[i], m);
		if (!q)
			break ;
		p[i] = q;
		n[i] = m;
		fill(q, m, (unsigned char)(i + 1));
		if (extra[i % 50])
		{
			note(&bad, verify(extra[i % 50], extra_n[i % 50], (unsigned char)(250 - i % 50)), extra_n[i % 50]);
			free(extra[i % 50]);
		}
		extra_n[i % 50] = mix_size(i + 11);
		extra[i % 50] = malloc(extra_n[i % 50]);
		note(&bad, extra[i % 50] != NULL, extra_n[i % 50]);
		if (extra[i % 50])
			fill(extra[i % 50], extra_n[i % 50], (unsigned char)(250 - i % 50));
	}
	for (size_t i = 0; i < MIX_N; i++)
		note(&bad, p[i] != NULL && verify(p[i], n[i], (unsigned char)(i + 1)), n[i]);
	report(&bad, "300 blocs realloues vers des tailles variees avec malloc/free intercales : aucun contenu corrompu");
	for (size_t i = MIX_N; i-- > 0;)
		free(p[i]);
	for (size_t i = 0; i < 50; i++)
		free(extra[i]);
	check(still_works(), "malloc fonctionne apres ces cycles");
}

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

/* ================= PARTIE B : specifique au projet ================= */

#ifndef GLIBC_MODE

/* Un realloc qui deplace le bloc doit liberer l'ancien : sinon fuite. */
static void	test_realloc_no_leak(void)
{
	static const size_t	rs[] = {1, 20, 128, 129, 500, 1024, 1025, 5000, 100000};
	t_bad				bad = {0, 0, 0, 0};

	for (size_t a = 0; a < sizeof(rs) / sizeof(rs[0]); a++)
	{
		for (size_t b = 0; b < sizeof(rs) / sizeof(rs[0]); b++)
		{
			void	*p = malloc(rs[a]);
			void	*q;
			char	section;

			if (!p)
			{
				note_pair(&bad, 0, rs[a], rs[b]);
				continue ;
			}
			q = realloc(p, rs[b]);
			section = (q == p) ? expected_section(rs[a]) : expected_section(rs[b]);
			note_pair(&bad, q != NULL && state_is(1, rs[b]) && has_block(q, rs[b], section), rs[a], rs[b]);
			free(q ? q : p);
			note_pair(&bad, state_is(0, 0), rs[a], rs[b]);
		}
	}
	report(&bad, "realloc de toutes les paires de tailles : un seul bloc affiche, puis retour a l'etat initial apres free (aucune fuite)");
}

/* L'ancien pointeur d'un realloc qui a deplace le bloc n'est plus valide : free l'ignore. */
static void	test_free_old_after_realloc(void)
{
	static const size_t	from[] = {20, 500, 5000, 50000};
	static const size_t	to[] = {500, 5000, 100000, 100000000};
	t_bad				bad = {0, 0, 0, 0};

	for (size_t i = 0; i < sizeof(from) / sizeof(from[0]); i++)
	{
		unsigned char	*p = malloc(from[i]);
		unsigned char	*q;

		if (!p)
		{
			note_pair(&bad, 0, from[i], to[i]);
			continue ;
		}
		fill(p, from[i], 7);
		q = realloc(p, to[i]);
		if (!q)
		{
			note_pair(&bad, 0, from[i], to[i]);
			free(p);
			continue ;
		}
		if (q != p)
			free(p);
		note_pair(&bad, state_is(1, to[i]) && verify(q, from[i], 7), from[i], to[i]);
		free(q);
		note_pair(&bad, state_is(0, 0), from[i], to[i]);
	}
	report(&bad, "free de l'ancien pointeur apres un realloc qui deplace le bloc : ignore, le nouveau bloc reste intact");
}

static void	test_mixed_leaks(void)
{
	t_bad	bad = {0, 0, 0, 0};
	void	*p;

	for (size_t i = 0; i < 3000; i++)
	{
		size_t	n = mix_size(i);

		p = malloc(n);
		if (p)
			p = realloc(p, mix_size(i * 5 + 1));
		note(&bad, p != NULL, n);
		free(p);
		if (i % 300 == 299)
			note(&bad, state_is(0, 0), n);
	}
	report(&bad, "3000 cycles malloc + realloc + free de tailles variees : Total revenu a l'etat initial");
}

#endif /* GLIBC_MODE */

/* ================================== Lanceur ================================== */

int	main(int argc, char **argv)
{
	static const t_entry	tests[] = {
		{"A1 gros blocs : malloc puis realloc", test_big_blocks},
		{"A2 realloc de tailles variees avec malloc/free intercales", test_interleave},
		{"A3 stress aleatoire", test_stress},
#ifndef GLIBC_MODE
		{"B1 realloc : aucune fuite pour toutes les paires de tailles", test_realloc_no_leak},
		{"B2 free de l'ancien pointeur apres realloc", test_free_old_after_realloc},
		{"B3 fuites : malloc + realloc + free", test_mixed_leaks},
#endif
	};

	return run_suite("malloc + realloc + free", tests, sizeof(tests) / sizeof(tests[0]), argc, argv);
}
