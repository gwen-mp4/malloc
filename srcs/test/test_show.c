/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   test_show.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/18 11:55:52 by gwen              #+#    #+#             */
/*   Updated: 2026/12/18 13:18:54 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../inc/malloc.h"
#include <fcntl.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>

#define OUT_MAX (1 << 17)
#define ORDER_COUNT 400
#define SLOTS 48
#define ROUNDS 6000
#define TMP_FILE "/tmp/test_show_alloc_mem.txt"

extern void	show_alloc_mem(void);

typedef struct s_stats
{
	size_t	total;
	size_t	blocks;
	size_t	sum;
	int		has_total;
	int		sorted;
	int		coherent;
}	t_stats;

typedef struct s_slot
{
	void	*ptr;
	size_t	size;
}	t_slot;

static char			g_out[OUT_MAX];
static t_stats		g_base;
static int			g_failed;
static uint64_t		g_seed = 88172645463325252ULL;

/* ---------- affichage du test ---------- */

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

/* ---------- capture de show_alloc_mem ---------- */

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

/* ---------- lecture de la sortie ---------- */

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
		return (NULL);
	s += 2;
	*out = 0;
	while ((digit = hex_value(*s)) >= 0)
	{
		*out = *out * 16 + (uintptr_t)digit;
		s++;
	}
	return (s);
}

static const char	*parse_num(const char *s, size_t *out)
{
	if (*s < '0' || *s > '9')
		return (NULL);
	*out = 0;
	while (*s >= '0' && *s <= '9')
		*out = *out * 10 + (size_t)(*s++ - '0');
	return (s);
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
	return (st);
}

static t_stats	snapshot(void)
{
	capture();
	return (analyze());
}

/* Etat attendu par rapport a l'etat initial : n lignes, `bytes` octets. */
static int	state_is(size_t blocks, size_t bytes)
{
	t_stats	st = snapshot();

	return (st.has_total && st.coherent && st.sorted && st.sum == st.total
		&& st.blocks == g_base.blocks + blocks
		&& st.total == g_base.total + bytes);
}

/* ---------- recherche d'un bloc precis dans la sortie ---------- */

static char	*fmt_str(char *dst, const char *s)
{
	while (*s)
		*dst++ = *s++;
	return (dst);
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
	return (dst);
}

static char	*fmt_dec(char *dst, size_t n)
{
	char	tmp[21];
	int		i = 0;

	do {
		tmp[i++] = '0' + n % 10;
		n /= 10;
	} while (n);
	while (i)
		*dst++ = tmp[--i];
	return (dst);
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
	return (cat);
}

static char	expected_section(size_t size)
{
	if (size <= 128)
		return 'T';
	return (size <= 1024 ? 'S' : 'L');
}

/* La ligne exacte "0xDEBUT - 0xFIN : n bytes" doit etre dans la bonne section. */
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

/* ---------- tests ---------- */

static void	test_format(void)
{
	check(g_base.has_total && g_base.coherent && g_base.sorted
		&& g_base.sum == g_base.total,
		"etat initial : sortie bien formee, ligne Total presente et coherente");
}

static void	test_sections(void)
{
	void	*t = malloc(42);
	void	*s = malloc(300);
	void	*l = malloc(5000);

	check(state_is(3, 42 + 300 + 5000),
		"3 allocations : 3 lignes, Total = somme des tailles demandees");
	check(has_block(t, 42, 'T'), "ligne exacte de 42 octets dans la section TINY");
	check(has_block(s, 300, 'S'), "ligne exacte de 300 octets dans la section SMALL");
	check(has_block(l, 5000, 'L'), "ligne exacte de 5000 octets dans la section LARGE");
	free(t);
	free(s);
	free(l);
	check(state_is(0, 0), "tout libere : plus aucune ligne, Total revenu a l'etat initial");
}

static void	test_boundaries(void)
{
	static const size_t	sizes[] = {1, 128, 129, 1024, 1025};
	void				*p[5];
	int					ok = 1;
	size_t				bytes = 0;

	for (int i = 0; i < 5; i++)
	{
		p[i] = malloc(sizes[i]);
		bytes += sizes[i];
	}
	capture();
	for (int i = 0; i < 5; i++)
		if (!has_block(p[i], sizes[i], expected_section(sizes[i])))
			ok = 0;
	check(ok, "tailles 1/128/129/1024/1025 : bonne section et taille demandee affichee");
	check(state_is(5, bytes), "bornes : Total egal a la somme des tailles demandees");
	for (int i = 0; i < 5; i++)
		free(p[i]);
	check(state_is(0, 0), "bornes : tout libere, aucun leak");
}

static void	test_invalid_free(void)
{
	int		local;
	char	*p = malloc(20);
	char	*q = malloc(50000);

	free(&local);
	free(p + 1);
	free(q + 100);
	check(state_is(2, 20 + 50000) && has_block(p, 20, 'T') && has_block(q, 50000, 'L'),
		"free invalides (pile, milieu de bloc) : l'affichage ne change pas");
	free(p);
	free(p);
	free(q);
	free(q);
	check(state_is(0, 0), "double free : Total ne descend pas sous l'etat initial");
}

static void	test_realloc_display(void)
{
	static const size_t	sizes[] = {20, 50, 10, 500, 5000, 30, 128, 129, 1025, 1024, 1};
	void				*p = NULL;
	int					ok = 1;

	for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++)
	{
		p = i == 0 ? malloc(sizes[0]) : realloc(p, sizes[i]);
		if (!p)
		{
			ok = 0;
			break ;
		}
		if (!state_is(1, sizes[i]) || !has_block(p, sizes[i], expected_section(sizes[i])))
		{
			ok = 0;
			write(1, "  echec apres realloc vers ", 27);
			put_size(sizes[i]);
			write(1, "\n", 1);
		}
	}
	check(ok, "realloc : l'affichage suit la taille demandee et la categorie");
	free(p);
	check(state_is(0, 0), "realloc : aucun bloc oublie apres le free final");
}

static size_t	order_size(int i)
{
	if (i % 3 == 0)
		return 20;
	if (i % 3 == 1)
		return 500;
	return 5000 + (size_t)i;
}

static void	test_order(void)
{
	void	*p[ORDER_COUNT];
	size_t	bytes = 0;
	size_t	live = 0;
	int		ok = 1;

	for (int i = 0; i < ORDER_COUNT; i++)
	{
		p[i] = malloc(order_size(i));
		if (!p[i])
			ok = 0;
		else
		{
			bytes += order_size(i);
			live++;
		}
	}
	check(ok && state_is(live, bytes),
		"400 allocations (plusieurs heaps par categorie) : adresses croissantes, Total juste");
	for (int i = 0; i < ORDER_COUNT; i += 2)
	{
		if (!p[i])
			continue ;
		free(p[i]);
		p[i] = NULL;
		bytes -= order_size(i);
		live--;
	}
	check(state_is(live, bytes),
		"un bloc sur deux libere : lignes et Total mis a jour, ordre conserve");
	for (int i = 0; i < ORDER_COUNT; i++)
		free(p[i]);
	check(state_is(0, 0), "400 allocations liberees : retour a l'etat initial");
}

static void	test_large_cycle(void)
{
	int	ok = 1;

	for (int i = 0; i < 2000; i++)
	{
		void	*p = malloc(1000000);

		if (!p)
		{
			ok = 0;
			break ;
		}
		free(p);
	}
	check(ok && state_is(0, 0),
		"2000 cycles malloc/free de 1 Mo : aucun LARGE oublie (a lancer sous ulimit -v)");
}

/* ---------- test aleatoire ---------- */

static uint64_t	next_rand(void)
{
	g_seed ^= g_seed << 13;
	g_seed ^= g_seed >> 7;
	g_seed ^= g_seed << 17;
	return g_seed;
}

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

static int	shown_ok(const t_slot *slots)
{
	size_t	live = 0;
	size_t	bytes = 0;
	int		ok;

	for (int i = 0; i < SLOTS; i++)
	{
		if (!slots[i].ptr)
			continue ;
		live++;
		bytes += slots[i].size;
	}
	ok = state_is(live, bytes);
	for (int i = 0; i < SLOTS; i++)
		if (slots[i].ptr && !has_block(slots[i].ptr, slots[i].size,
				expected_section(slots[i].size)))
			ok = 0;
	return ok;
}

static void	test_stress(void)
{
	t_slot	slots[SLOTS];
	t_slot	*s;
	void	*np;
	size_t	n;
	int		ok = 1;
	int		shown = 1;

	memset(slots, 0, sizeof(slots));
	for (int round = 0; round < ROUNDS; round++)
	{
		s = &slots[next_rand() % SLOTS];
		n = random_size();
		if (!s->ptr)
		{
			np = malloc(n);
			if (!np)
				{ ok = 0; continue ; }
			s->ptr = np;
			s->size = n;
		}
		else if (next_rand() % 2)
		{
			free(s->ptr);
			s->ptr = NULL;
			s->size = 0;
		}
		else
		{
			np = realloc(s->ptr, n);
			if (!np)
				{ ok = 0; continue ; }
			s->ptr = np;
			s->size = n;
		}
		if (s->ptr)
			memset(s->ptr, 0xAB, s->size);
		if (round % 200 == 0 && !shown_ok(slots))
			shown = 0;
	}
	check(ok, "stress : aucun malloc/realloc n'a echoue");
	check(shown, "stress : show_alloc_mem coherent avec les allocations vivantes (toutes les 200 operations)");
	for (int i = 0; i < SLOTS; i++)
		free(slots[i].ptr);
	check(state_is(0, 0), "stress : apres tout liberer, aucun leak");
}

/* ---------- affichage pour comparer a l'oeil avec le sujet ---------- */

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

int	main(int argc, char **argv)
{
	(void)argv;
	if (argc > 1)
		return (demo(), 0);
	g_base = snapshot();
	test_format();
	test_sections();
	test_boundaries();
	test_invalid_free();
	test_realloc_display();
	test_order();
	test_large_cycle();
	test_stress();
	return g_failed != 0;
}
