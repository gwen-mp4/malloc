/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   test_common.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/26 11:17:51 by gwen              #+#    #+#             */
/*   Updated: 2026/12/26 11:17:57 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

/*
** test_common.c : outils communs (voir test_common.h)
*/

#include "test_common.h"
#include <fcntl.h>
#include <signal.h>
#include <sys/resource.h>
#include <sys/wait.h>

int				g_failed;
uint64_t		g_seed = 88172645463325252ULL;
void			*g_ptrs[MAX_PTRS];
size_t			g_lens[MAX_PTRS];

static int			g_list_only;
static int			g_bad_count;
static const char	*g_bad_titles[64];
static const char	*g_filter;

const size_t	g_sizes[SIZES_COUNT] = {
	1, 2, 3, 7, 8, 9, 15, 16, 17, 24, 31, 32, 33, 48, 63, 64, 65, 100,
	127, 128, 129, 200, 255, 256, 257, 500, 511, 512, 513, 1000, 1023,
	1024, 1025, 1500, 2047, 2048, 2049, 4000, 4031, 4032, 4033, 4095,
	4096, 4097, 5000, 8128, 8129, 8191, 8192, 8193, 10000, 65535, 65536,
	65537, 100000, 1000000, 1048577, 5000000
};

const size_t	g_huge[HUGE_COUNT] = {
	SIZE_MAX, SIZE_MAX - 1, SIZE_MAX - 15, SIZE_MAX - 16, SIZE_MAX - 31,
	SIZE_MAX - 32, SIZE_MAX - 63, SIZE_MAX - 64, SIZE_MAX - 4095,
	SIZE_MAX - 4096, SIZE_MAX - 8191, SIZE_MAX - 65536, SIZE_MAX / 2 + 1,
	SIZE_MAX / 2, ((size_t)1 << 62), ((size_t)1 << 60), ((size_t)1 << 56),
	((size_t)1 << 50)
};

/* ================================ Affichage ================================ */

void	put_str(const char *s)
{
	ssize_t	ret = write(1, s, strlen(s));

	(void)ret;
}

void	put_num(size_t n)
{
	char	buf[21];
	size_t	i = sizeof(buf);
	ssize_t	ret;

	do {
		buf[--i] = (char)('0' + n % 10);
		n /= 10;
	} while (n);
	ret = write(1, buf + i, sizeof(buf) - i);
	(void)ret;
}

void	check(int ok, const char *name)
{
	put_str(ok ? "✅[OK]   " : "❌[FAIL] ");
	put_str(name);
	put_str("\n");
	if (!ok)
		g_failed++;
}

void	note(t_bad *bad, int ok, size_t n)
{
	if (ok || bad->failed)
		return ;
	bad->failed = 1;
	bad->n = n;
}

void	note_pair(t_bad *bad, int ok, size_t n, size_t m)
{
	if (ok || bad->failed)
		return ;
	note(bad, 0, n);
	bad->m = m;
	bad->pair = 1;
}

void	report(const t_bad *bad, const char *name)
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

/* ============================ Donnees de test ============================ */

uint64_t	next_rand(void)
{
	g_seed ^= g_seed << 13;
	g_seed ^= g_seed >> 7;
	g_seed ^= g_seed << 17;
	return g_seed;
}

/* Motif dependant de la position : detecte aussi les decalages et les copies mal placees. */
unsigned char	pat(unsigned char tag, size_t i)
{
	return (unsigned char)(tag * 29u + i * 7u + (i >> 9));
}

void	fill(void *p, size_t n, unsigned char tag)
{
	unsigned char	*bytes = p;

	for (size_t i = 0; i < n; i++)
		bytes[i] = pat(tag, i);
}

int	verify(const void *p, size_t n, unsigned char tag)
{
	const unsigned char	*bytes = p;

	for (size_t i = 0; i < n; i++)
		if (bytes[i] != pat(tag, i))
			return 0;
	return 1;
}

int	is_aligned(const void *p)
{
	return ((uintptr_t)p % 16) == 0;
}

/* malloc + ecriture complete + relecture + free */
int	works(size_t n)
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

int	still_works(void)
{
	return works(24) && works(700) && works(9000);
}

int	fails(size_t n)
{
	void	*p = malloc(n);

	if (!p)
		return 1;
	free(p);
	return 0;
}

/* malloc(0) : NULL ou pointeur unique, aligne, liberable. */
int	zero_alloc_ok(void)
{
	void	*a = malloc(0);
	void	*b = malloc(0);
	int		ok;

	ok = (!a || is_aligned(a)) && (!b || is_aligned(b)) && !(a && a == b);
	free(a);
	free(b);
	return ok;
}

int	limit_is_effective(void)
{
	struct rlimit	rl;

	return (getrlimit(RLIMIT_AS, &rl) == 0 && rl.rlim_cur != RLIM_INFINITY
		&& rl.rlim_cur < (rlim_t)2500000000UL);
}

size_t	mix_size(size_t i)
{
	return g_sizes[i % MIX_COUNT];
}

size_t	random_size(void)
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

char	expected_section(size_t n)
{
	if (n <= CFG_TINY_MAX)
		return 'T';
	return (n <= CFG_SMALL_MAX ? 'S' : 'L');
}

int	has_overlap(const t_slot *slots, int count)
{
	for (int i = 0; i < count; i++)
		for (int j = i + 1; j < count; j++)
			if (slots[i].ptr && slots[j].ptr
				&& (uintptr_t)slots[i].ptr < (uintptr_t)slots[j].ptr + slots[j].size
				&& (uintptr_t)slots[j].ptr < (uintptr_t)slots[i].ptr + slots[i].size)
				return 1;
	return 0;
}

/* ================== Outils de la partie B : lire show_alloc_mem ================== */

#ifndef GLIBC_MODE

# define OUT_MAX (1 << 17)
# define TMP_FILE "/tmp/test_malloc_show.txt"

int		g_global;
char	g_why[256];
t_stats	g_base;

static char	g_out[OUT_MAX];

void	capture(void)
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

const char	*capture_text(void)
{
	return g_out;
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

static int	rank_of(char c)
{
	return (c == 'T' ? 0 : c == 'S' ? 1 : 2);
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
	t_stats		st = {0, 0, 0, 0, 1, 1, 1};
	const char	*line = g_out;
	char		cat = 0;
	int			rank_prev = 0;
	uintptr_t	last = 0;

	while (*line)
	{
		if (is_header(line))
		{
			if (CFG_CATEGORY_ORDER && rank_of(line[0]) < rank_prev)
				st.cats_ok = 0;
			rank_prev = rank_of(line[0]);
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

t_stats	snapshot(void)
{
	capture();
	return analyze();
}

/* Etat attendu par rapport a l'etat initial : `blocks` lignes de plus, `bytes` octets de plus. */
int	state_is(size_t blocks, size_t bytes)
{
	t_stats	st = snapshot();

	return (st.has_total && st.coherent && st.sorted && st.cats_ok && st.sum == st.total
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
int	has_block(const void *p, size_t n, char cat)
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

static void	why_text(const char *msg)
{
	*fmt_str(g_why, msg) = '\0';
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
int	show_matches(const t_slot *slots, int count)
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
		return (why_text("ligne \"Total : N bytes\" absente ou illisible"), 0);
	if (!st.coherent)
		return (why_text("une ligne de bloc est mal formee, ou fin != debut + taille"), 0);
	if (!st.sorted)
		return (why_text("adresses non croissantes dans une categorie"), 0);
	if (!st.cats_ok)
		return (why_text("sections pas dans l'ordre TINY, puis SMALL, puis LARGE"), 0);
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

/* ================================== Lanceur ================================== */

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

int	run_suite(const char *name, const t_entry *tests, size_t count, int argc, char **argv)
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
	{
		put_str("Suite : ");
		put_str(name);
#ifndef GLIBC_MODE
		put_str(" (mode projet : parties A et B)\n");
#else
		put_str(" (mode glibc : partie A seule, validation des tests)\n");
#endif
	}
	for (size_t i = 0; i < count; i++)
		run(tests[i].title, tests[i].fn);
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
	put_str("Detail : relance avec le titre (ex. ./test_malloc \"B6 \"), ou | grep -E 'FAIL|CRASH'\n");
	return 1;
}
