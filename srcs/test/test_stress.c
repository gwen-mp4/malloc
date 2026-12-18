/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   test_stress.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/17 11:32:48 by gwen              #+#    #+#             */
/*   Updated: 2026/12/18 13:18:52 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>

#define SLOTS 64
#define ROUNDS 20000

typedef struct s_slot
{
	unsigned char	*ptr;
	size_t			size;
	unsigned char	tag;
}	t_slot;

static int		g_failed;
static uint64_t	g_seed = 88172645463325252ULL;

static void	put_size(size_t n)
{
	char	buf[21];
	size_t	i = sizeof(buf);

	do {
		buf[--i] = '0' + n % 10;
		n /= 10;
	} while (n);
	write(1, buf + i, sizeof(buf) - i);
}

static void	check(int ok, const char *name)
{
	write(1, ok ? "✅[OK]     " : "❌[FAIL]   ", 10);
	write(1, name, strlen(name));
	write(1, "\n", 1);
	if (!ok)
		g_failed++;
}

static uint64_t	next_rand(void)
{
	g_seed ^= g_seed << 13;
	g_seed ^= g_seed >> 7;
	g_seed ^= g_seed << 17;
	return g_seed;
}

static int	is_filled(const void *ptr, unsigned char c, size_t len)
{
	const unsigned char	*bytes = ptr;

	for (size_t i = 0; i < len; i++)
		if (bytes[i] != c)
			return 0;
	return 1;
}

static int	is_aligned(const void *ptr)
{
	return ((uintptr_t)ptr % 16) == 0;
}

/* Force un parcours des trois listes : detecte un maillon "mort". */
static void	touch_lists(void)
{
	static int	dummy;

	free(&dummy);
	free(realloc(NULL, 10));
	free(malloc(500));
	free(malloc(5000));
}

/* ---------- LARGE : cycle de vie ---------- */

static void	test_large_cycle(void)
{
	int				ok = 1;
	unsigned char	*p;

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
	check(ok, "3000 cycles malloc/free de 1 Mo (sous ulimit -v 262144)");
}

static void	test_large_order(void)
{
	unsigned char	*p[5];
	size_t			len[5];
	int				ok = 1;

	for (int i = 0; i < 5; i++)
	{
		len[i] = 20000 * (i + 1);
		p[i] = malloc(len[i]);
		if (!p[i])
			ok = 0;
		else
			memset(p[i], 0x10 + i, len[i]);
	}
	check(ok, "LARGE : 5 allocations");
	if (!ok)
		return ;
	free(p[2]);
	touch_lists();
	free(p[4]);
	touch_lists();
	free(p[0]);
	touch_lists();
	check(is_filled(p[1], 0x11, len[1]) && is_filled(p[3], 0x13, len[3]),
		"LARGE : liberer milieu, tete, queue laisse les autres intacts");
	free(p[1]);
	touch_lists();
	free(p[3]);
	touch_lists();
	check(1, "LARGE : liste parcourable apres avoir tout libere");
}

static void	test_large_invalid(void)
{
	unsigned char	*p = malloc(50000);

	if (!p)
		return (check(0, "LARGE : malloc(50000)"));
	memset(p, 0x5A, 50000);
	free(p + 100);
	check(is_filled(p, 0x5A, 50000),
		"LARGE : free(p + 100) ignore, le bloc reste intact");
	free(p);
	free(p);
	touch_lists();
	check(1, "LARGE : double free sans crash");
}

/* ---------- TINY / SMALL : trous dans une heap ---------- */

static void	test_holes(size_t size, const char *name)
{
	void	*p[300];
	void	*q[150];
	int		ok = 1;

	for (int i = 0; i < 300; i++)
	{
		p[i] = malloc(size);
		if (p[i])
			memset(p[i], i % 200 + 1, size);
		else
			ok = 0;
	}
	for (int i = 1; i < 300; i += 2)
		free(p[i]);
	for (int i = 0; i < 150; i++)
	{
		q[i] = malloc(size);
		if (q[i])
			memset(q[i], 0xEE, size);
		else
			ok = 0;
	}
	for (int i = 0; i < 300; i += 2)
		if (!p[i] || !is_filled(p[i], i % 200 + 1, size))
			ok = 0;
	for (int i = 0; i < 150; i++)
		if (!q[i] || !is_filled(q[i], 0xEE, size))
			ok = 0;
	check(ok, name);
	for (int i = 0; i < 300; i += 2)
		free(p[i]);
	for (int i = 0; i < 150; i++)
		free(q[i]);
}

/* ---------- realloc ---------- */

static void	test_realloc_matrix(void)
{
	static const size_t	sizes[] = {1, 20, 128, 129, 500, 1024, 1025, 5000,
		100000};
	const size_t		count = sizeof(sizes) / sizeof(sizes[0]);
	int					ok = 1;

	for (size_t a = 0; a < count; a++)
	{
		for (size_t b = 0; b < count; b++)
		{
			size_t			keep = sizes[a] < sizes[b] ? sizes[a] : sizes[b];
			unsigned char	*p = malloc(sizes[a]);
			unsigned char	*q;

			if (!p)
				{ ok = 0; continue ; }
			memset(p, 0x77, sizes[a]);
			q = realloc(p, sizes[b]);
			if (!q || !is_filled(q, 0x77, keep) || !is_aligned(q))
			{
				ok = 0;
				write(1, "  echec realloc ", 16);
				put_size(sizes[a]);
				write(1, " -> ", 4);
				put_size(sizes[b]);
				write(1, "\n", 1);
				continue ;
			}
			memset(q, 0x99, sizes[b]);
			if (!is_filled(q, 0x99, sizes[b]))
				ok = 0;
			free(q);
		}
	}
	check(ok, "realloc : toutes les combinaisons de tailles et categories");
}

static void	test_realloc_semantics(void)
{
	static const size_t	sizes[] = {20, 500, 5000};
	unsigned char		*p;
	int					ok = 1;

	for (int i = 0; i < 3; i++)
	{
		p = malloc(sizes[i]);
		if (!p)
			{ ok = 0; continue ; }
		memset(p, 0x31, sizes[i]);
		if (realloc(p, sizes[i]) != p)
			ok = 0;
		if (realloc(p, SIZE_MAX) != NULL || !is_filled(p, 0x31, sizes[i]))
			ok = 0;
		free(p);
	}
	check(ok, "realloc meme taille : meme pointeur ; echec : ancien bloc intact");
	p = malloc(100000);
	if (!p)
		return (check(0, "realloc LARGE -> TINY : malloc"));
	memset(p, 0x42, 100000);
	p = realloc(p, 10);
	check(p && is_filled(p, 0x42, 10), "realloc LARGE -> TINY : donnees conservees");
	free(p);
	touch_lists();
	check(realloc(malloc(40), 0) == NULL, "realloc(p, 0) renvoie NULL");
}

/* ---------- test aleatoire ---------- */

static size_t	random_size(void)
{
	static const size_t	edges[4] = {128, 129, 1024, 1025};
	uint64_t			r = next_rand();

	if (r % 20 == 0)
		return edges[(r >> 16) % 4];
	if (r % 10 < 5)
		return (r >> 16) % 128 + 1;
	if (r % 10 < 8)
		return (r >> 16) % 896 + 129;
	return (r >> 16) % 100000 + 1025;
}

static int	has_overlap(const t_slot *slots)
{
	for (int i = 0; i < SLOTS; i++)
		for (int j = i + 1; j < SLOTS; j++)
			if (slots[i].ptr && slots[j].ptr
				&& (uintptr_t)slots[i].ptr < (uintptr_t)slots[j].ptr + slots[j].size
				&& (uintptr_t)slots[j].ptr < (uintptr_t)slots[i].ptr + slots[i].size)
				return 1;
	return 0;
}

static void	test_stress(void)
{
	t_slot	slots[SLOTS];
	t_slot	*s;
	int		ok = 1, aligned = 1, intact = 1, overlap = 0;

	memset(slots, 0, sizeof(slots));
	for (int round = 0; round < ROUNDS; round++)
	{
		s = &slots[next_rand() % SLOTS];
		if (!s->ptr)
		{
			s->size = random_size();
			s->tag = round % 250 + 1;
			s->ptr = malloc(s->size);
			if (!s->ptr)
				{ ok = 0; continue ; }
			aligned &= is_aligned(s->ptr);
			memset(s->ptr, s->tag, s->size);
		}
		else if (next_rand() % 2)
		{
			intact &= is_filled(s->ptr, s->tag, s->size);
			free(s->ptr);
			s->ptr = NULL;
		}
		else
		{
			size_t			new_size = random_size();
			size_t			keep = new_size < s->size ? new_size : s->size;
			unsigned char	*np = realloc(s->ptr, new_size);

			if (!np)
				{ ok = 0; continue ; }
			intact &= is_filled(np, s->tag, keep);
			aligned &= is_aligned(np);
			s->ptr = np;
			s->size = new_size;
			memset(np, s->tag, new_size);
		}
		if (round % 500 == 0 && has_overlap(slots))
			overlap = 1;
	}
	for (int i = 0; i < SLOTS; i++)
	{
		if (slots[i].ptr)
			intact &= is_filled(slots[i].ptr, slots[i].tag, slots[i].size);
		free(slots[i].ptr);
	}
	check(ok, "stress : aucun malloc/realloc n'a echoue");
	check(intact, "stress : contenu intact a chaque free/realloc");
	check(aligned, "stress : tous les pointeurs alignes sur 16");
	check(!overlap, "stress : aucune allocation vivante ne se chevauche");
}

int	main(void)
{
	test_large_cycle();
	test_large_order();
	test_large_invalid();
	test_holes(20, "TINY : trous reutilises sans ecraser les blocs voisins");
	test_holes(500, "SMALL : trous reutilises sans ecraser les blocs voisins");
	test_realloc_matrix();
	test_realloc_semantics();
	test_stress();
	return g_failed != 0;
}
