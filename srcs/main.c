/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 13:55:44 by gwen              #+#    #+#             */
/*   Updated: 2026/12/11 11:55:59 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>

#define N 300

static int	g_failed;

static void	check(int ok, const char *name)
{
	write(1, ok ? "[OK]   " : "[FAIL] ", 7);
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

/* Doit tourner en premier : suppose que la heap est encore vierge. */
static void	test_reuse(void)
{
	void	*p = malloc(20);
	void	*q;

	free(p);
	q = malloc(20);
	check(p != NULL && q == p, "free puis malloc reutilise le meme bloc");
	free(q);
}

static void	test_basic(void)
{
	void	*a = malloc(1);
	void	*b = malloc(20);
	void	*c = malloc(100);

	check(a && b && c, "malloc(1), malloc(20), malloc(100) != NULL");
	check(a != b && b != c && a != c, "les pointeurs sont distincts");
	check(((uintptr_t)a | (uintptr_t)b | (uintptr_t)c) % 16 == 0,
		"pointeurs alignes sur 16 octets");
	if (c)
	{
		memset(c, 0x42, 100);
		check(is_filled(c, 0x42, 100), "ecriture/lecture de 100 octets");
	}
	check(malloc(0) == NULL, "malloc(0) renvoie NULL (choix de ton projet)");
	free(a);
	free(b);
	free(c);
}

static void	test_limit(void)
{
	void	*p = malloc(128);

	check(p != NULL, "malloc(128) : limite haute de TINY");
	if (p)
	{
		memset(p, 0x11, 128);
		check(is_filled(p, 0x11, 128), "128 octets utilisables dans ce bloc");
	}
	free(p);
}

static void	test_many(void)
{
	void	*ptrs[N];
	int		ok = 1;

	for (int i = 0; i < N; i++)
	{
		ptrs[i] = malloc(20);
		if (ptrs[i])
			memset(ptrs[i], i % 250 + 1, 20);
		else
			ok = 0;
	}
	check(ok, "300 malloc(20) reussissent (plusieurs heaps)");
	ok = 1;
	for (int i = 0; i < N; i++)
		if (!ptrs[i] || !is_filled(ptrs[i], i % 250 + 1, 20))
			ok = 0;
	check(ok, "aucune allocation n'ecrase une autre");
	for (int i = 0; i < N; i++)
		free(ptrs[i]);
}

static void	test_free_safety(void)
{
	int		local;
	void	*p = malloc(20);
	void	*q1;
	void	*q2;

	free(NULL);
	free(&local);
	free((char *)p + 1);
	free(p);
	free(p);
	check(1, "free(NULL), pointeur invalide, double free : pas de crash");
	q1 = malloc(20);
	q2 = malloc(20);
	check(q1 && q2 && q1 != q2, "apres un double free, pas de bloc donne 2 fois");
	free(q1);
	free(q2);
}

static void	test_realloc(void)
{
	int		local;
	void	*p = realloc(NULL, 20);
	void	*r;

	check(p != NULL, "realloc(NULL, 20) se comporte comme malloc");
	if (!p)
		return ;
	memset(p, 0x2A, 20);
	check(realloc(p, 10) == p && is_filled(p, 0x2A, 10),
		"reduction : meme pointeur, donnees conservees");
	check(realloc(p, 50) == p && is_filled(p, 0x2A, 20),
		"agrandissement dans la capacite du bloc : meme pointeur");
	check(realloc(p, 1000) == NULL && is_filled(p, 0x2A, 20),
		"trop grand (pas de SMALL) : NULL, ancien bloc intact");
	check(realloc(&local, 10) == NULL, "realloc sur pointeur invalide : NULL");
	check(realloc(p, 0) == NULL, "realloc(p, 0) libere et renvoie NULL");
	r = malloc(20);
	free(r);
	check(realloc(r, 10) == NULL, "realloc sur bloc deja libere : NULL");
}

int	main(void)
{
	test_reuse();
	test_basic();
	test_limit();
	test_many();
	test_free_safety();
	test_realloc();
	return g_failed != 0;
}
