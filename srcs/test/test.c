/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   test.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 13:55:44 by gwen              #+#    #+#             */
/*   Updated: 2026/12/18 13:18:45 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>

#define LARGE_FREE_READY 1	/* passer a 1 quand free/realloc gerent LARGE */

static int	g_failed;

static void	check(int ok, const char *name)
{
	write(1, ok ? "✅[OK]     " : "❌[FAIL]   ", 10);
	write(1, name, strlen(name));
	write(1, "\n", 1);
	if (!ok)
		g_failed++;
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

static void	release_large(void *ptr)
{
	if (LARGE_FREE_READY)
		free(ptr);
}

/* Doivent tourner en premier : supposent des heaps vierges. */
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
	check(t != NULL && t2 == t, "TINY : free puis malloc reutilise le bloc");
	check(s != NULL && s2 == s, "SMALL : free puis malloc reutilise le bloc");
	free(t2);
	free(s2);
}

static void	test_basic(void)
{
	void	*t = malloc(1);
	void	*s = malloc(300);
	void	*l = malloc(5000);

	check(t && s && l, "malloc(1), malloc(300), malloc(5000) != NULL");
	check(t != s && s != l && t != l, "pointeurs distincts (3 categories)");
	check(is_aligned(t) && is_aligned(s) && is_aligned(l),
		"pointeurs alignes sur 16 octets (TINY, SMALL, LARGE)");
	check(malloc(0) == NULL, "malloc(0) renvoie NULL (choix de ton projet)");
	free(t);
	free(s);
	release_large(l);
}

static void	test_limits(void)
{
	void	*t = malloc(128);
	void	*s1 = malloc(129);
	void	*s2 = malloc(1024);
	void	*l = malloc(1025);

	check(t && s1 && s2 && l, "bornes 128, 129, 1024, 1025 : toutes non NULL");
	if (t)
		memset(t, 0x11, 128);
	if (s1)
		memset(s1, 0x22, 129);
	if (s2)
		memset(s2, 0x33, 1024);
	if (l)
		memset(l, 0x44, 1025);
	check(t && s1 && s2 && l
		&& is_filled(t, 0x11, 128) && is_filled(s1, 0x22, 129)
		&& is_filled(s2, 0x33, 1024) && is_filled(l, 0x44, 1025),
		"chaque bloc utilisable sur toute sa taille, sans ecrasement");
	free(t);
	free(s1);
	free(s2);
	release_large(l);
}

static void	test_many(size_t size, const char *ok_name, const char *overlap_name)
{
	void	*ptrs[300];
	int		ok = 1;

	for (int i = 0; i < 300; i++)
	{
		ptrs[i] = malloc(size);
		if (ptrs[i])
			memset(ptrs[i], i % 250 + 1, size);
		else
			ok = 0;
	}
	check(ok, ok_name);
	ok = 1;
	for (int i = 0; i < 300; i++)
		if (!ptrs[i] || !is_filled(ptrs[i], i % 250 + 1, size))
			ok = 0;
	check(ok, overlap_name);
	for (int i = 0; i < 300; i++)
		free(ptrs[i]);
}

static void	test_large(void)
{
	size_t	size_a = 10000;
	size_t	size_b = 1000000;
	void	*a = malloc(size_a);
	void	*b = malloc(size_b);

	check(a && b && a != b, "LARGE : malloc(10000) et malloc(1000000)");
	if (a)
		memset(a, 0xAA, size_a);
	if (b)
		memset(b, 0xBB, size_b);
	check(a && b && is_filled(a, 0xAA, size_a) && is_filled(b, 0xBB, size_b),
		"LARGE : toute la taille demandee est utilisable, sans chevauchement");
	check(malloc(SIZE_MAX) == NULL, "malloc(SIZE_MAX) renvoie NULL");
	check(malloc(SIZE_MAX - 10) == NULL,
		"malloc(SIZE_MAX - 10) renvoie NULL (debordement des en-tetes)");
	check(malloc((size_t)1 << 62) == NULL, "malloc(1 << 62) renvoie NULL");
	release_large(a);
	release_large(b);
}

static void	test_free_safety(void)
{
	int		local;
	void	*t = malloc(20);
	void	*s = malloc(500);
	void	*t2;
	void	*t3;

	free(NULL);
	free(&local);
	free((char *)t + 1);
	free((char *)s + 1);
	free(t);
	free(t);
	free(s);
	free(s);
	check(1, "free(NULL), pointeur invalide, double free : pas de crash");
	t2 = malloc(20);
	t3 = malloc(20);
	check(t2 && t3 && t2 != t3, "apres un double free, pas de bloc donne 2 fois");
	free(t2);
	free(t3);
}

static void	test_realloc(void)
{
	int		local;
	void	*p = realloc(NULL, 20);
	void	*s;
	void	*l;
	void	*f;
	void	*z;

	check(p != NULL, "realloc(NULL, 20) se comporte comme malloc");
	if (!p)
		return ;
	memset(p, 0x2A, 20);
	check(realloc(p, 10) == p && is_filled(p, 0x2A, 10),
		"reduction : meme pointeur, donnees conservees");
	check(realloc(p, 50) == p && is_filled(p, 0x2A, 20),
		"agrandissement dans la capacite du bloc : meme pointeur");
	s = realloc(p, 1000);
	check(s != NULL && s != p && is_filled(s, 0x2A, 20),
		"TINY -> SMALL : nouveau pointeur, donnees copiees");
	l = realloc(s, 5000);
	check(l != NULL && l != s && is_filled(l, 0x2A, 20),
		"SMALL -> LARGE : nouveau pointeur, donnees copiees");
	check(realloc(&local, 10) == NULL, "realloc sur pointeur invalide : NULL");
	f = malloc(20);
	free(f);
	check(realloc(f, 10) == NULL, "realloc sur bloc deja libere : NULL");
	z = malloc(20);
	check(realloc(z, 0) == NULL, "realloc(p, 0) libere et renvoie NULL");
	if (LARGE_FREE_READY && l)
	{
		check(realloc(l, 4000) == l && is_filled(l, 0x2A, 20),
			"LARGE : reduction, meme pointeur");
		l = realloc(l, 5000000);
		check(l != NULL && is_filled(l, 0x2A, 20),
			"LARGE : agrandissement, donnees conservees");
		free(l);
	}
}

int	main(void)
{
	test_reuse();
	test_basic();
	test_limits();
	test_many(20, "300 malloc(20) reussissent (plusieurs heaps TINY)",
		"TINY : aucune allocation n'ecrase une autre");
	test_many(500, "300 malloc(500) reussissent (plusieurs heaps SMALL)",
		"SMALL : aucune allocation n'ecrase une autre");
	test_large();
	test_free_safety();
	test_realloc();
	return g_failed != 0;
}
