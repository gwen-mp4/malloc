/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   test_threads.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/26 12:13:44 by gwen              #+#    #+#             */
/*   Updated: 2026/12/26 12:13:52 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

/*
** test_threads.c : tests de thread-safety (bonus) de malloc / realloc / free
**
** A : contrat multi-thread (valide aussi contre la glibc avec -DGLIBC_MODE,
**     dont le malloc est thread-safe : c'est ce qui valide les tests eux-memes)
** B : specifique au projet (show_alloc_mem en parallele, pointeurs invalides,
**     et, apres chaque test, retour de show_alloc_mem a l'etat initial)
**
** Compilation (ne pas oublier -pthread) :
**   glibc  : cc -O0 -fno-builtin -Wall -Wextra -Werror -pthread -DGLIBC_MODE \
**               test/test_threads.c test/test_common.c -o test_threads_glibc
**   projet : cc -O0 -fno-builtin -Wall -Wextra -Werror -pthread \
**               test/test_threads.c test/test_common.c \
**               -L. -lft_malloc -Wl,-rpath,'$ORIGIN' -o test_threads
** Options et lancement : voir test_common.h  ((ulimit -v 4000000; ./test_threads))
**
** Ce qu'un test de threads peut ou ne peut pas prouver :
**  - Une course de donnees est INTERMITTENTE : un test qui passe ne prouve pas
**    l'absence de bug. Il faut le relancer plusieurs fois (voir la boucle
**    ci-dessous) et avec plus de threads que de coeurs.
**  - Les symptomes d'une course : contenu corrompu, deux threads qui recoivent
**    le meme bloc, crash, blocage (SIGALRM) ou, en partie B, un show_alloc_mem
**    qui ne revient pas a l'etat initial.
**  - Un blocage (deadlock) est signale par [CRASH] signal 14 apres le delai.
**  - valgrind / ThreadSanitizer ne sont pas utilisables avec un malloc maison.
**
**   for i in $(seq 1 20); do ./test_threads | tail -1; done
*/

#include "test_common.h"
#include <pthread.h>
#include <sched.h>

#ifndef CFG_THREADS
# define CFG_THREADS	8		/* nombre de threads dans la plupart des tests */
#endif
#define POOL_MAX		64
#define BATCH			16
#define SHARED_SLOTS	256
#define PER_THREAD		1500

typedef struct s_worker
{
	pthread_t	tid;
	int			id;
	int			started;
	uint64_t	seed;
	int			ok;
	size_t		bad_size;
}	t_worker;

typedef struct s_cell
{
	unsigned char	*ptr;
	size_t			size;
}	t_cell;

static t_worker			g_pool[POOL_MAX];
static int				g_go;
static int				g_stop;
static pthread_mutex_t	g_slot_lock = PTHREAD_MUTEX_INITIALIZER;
static t_slot			g_shared[SHARED_SLOTS];
static t_cell			g_cells[CFG_THREADS][PER_THREAD];

/* ================================= Outils ================================= */

/* Generateur propre a chaque thread : next_rand() partage un etat global. */
static uint64_t	trand(uint64_t *s)
{
	*s ^= *s << 13;
	*s ^= *s >> 7;
	*s ^= *s << 17;
	return *s;
}

/* Taille aleatoire, surtout petite, avec les bornes TINY / SMALL / page. */
static size_t	tsize(uint64_t *s)
{
	static const size_t	edges[] = {1, CFG_TINY_MAX, CFG_TINY_MAX + 1,
		CFG_SMALL_MAX, CFG_SMALL_MAX + 1, 4031, 4032, 4033, 4096};
	uint64_t			r = trand(s);

	if (r % 4 == 0)
		return (r >> 20) % CFG_TINY_MAX + 1;
	if (r % 4 == 1)
		return (r >> 20) % (CFG_SMALL_MAX - CFG_TINY_MAX) + CFG_TINY_MAX + 1;
	if (r % 4 == 2)
		return edges[(r >> 20) % (sizeof(edges) / sizeof(edges[0]))];
	return (r >> 20) % 19000 + CFG_SMALL_MAX + 1;
}

static void	fail(t_worker *w, size_t n)
{
	if (!w->ok)
		return ;
	w->ok = 0;
	w->bad_size = n;
}

static void	wait_start(void)
{
	while (!__atomic_load_n(&g_go, __ATOMIC_ACQUIRE))
		sched_yield();
}

static void	reset_go(void)
{
	__atomic_store_n(&g_go, 0, __ATOMIC_RELEASE);
	__atomic_store_n(&g_stop, 0, __ATOMIC_RELEASE);
}

static void	release(void)
{
	__atomic_store_n(&g_go, 1, __ATOMIC_RELEASE);
}

static void	spawn(int id, void *(*fn)(void *))
{
	t_worker	*w = &g_pool[id];

	w->id = id;
	w->seed = 0x9E3779B97F4A7C15ULL * (uint64_t)(id + 1);
	w->ok = 1;
	w->bad_size = 0;
	w->started = pthread_create(&w->tid, NULL, fn, w) == 0;
	if (!w->started)
		w->ok = 0;
}

static void	join_range(int from, int to)
{
	for (int i = from; i < to; i++)
		if (g_pool[i].started)
			pthread_join(g_pool[i].tid, NULL);
}

static void	pool_run(void *(*fn)(void *), int count)
{
	reset_go();
	for (int i = 0; i < count; i++)
		spawn(i, fn);
	release();
	join_range(0, count);
}

static void	pool_report(int from, int to, const char *name)
{
	t_bad	bad = {0, 0, 0, 0};

	for (int i = from; i < to; i++)
		note(&bad, g_pool[i].ok, g_pool[i].bad_size);
	report(&bad, name);
}

/* Partie B : apres des threads, tout est libere, show_alloc_mem doit le confirmer. */
static void	clean_check(void)
{
#ifndef GLIBC_MODE
	check(state_is(0, 0),
		"retour a l'etat initial : aucun bloc perdu ni compte deux fois (courses sur les listes)");
#endif
	check(still_works(), "malloc fonctionne toujours apres les threads");
}

/* ================================ Travailleurs ================================ */

/* Lots de malloc, remplissage, relecture, free : un bloc donne a deux threads se voit. */
static void	*worker_cycle(void *arg)
{
	t_worker		*w = arg;
	unsigned char	*p[BATCH];
	size_t			n[BATCH];
	unsigned char	tag = (unsigned char)(w->id + 1);

	wait_start();
	for (int it = 0; it < 800; it++)
	{
		for (int i = 0; i < BATCH; i++)
		{
			n[i] = tsize(&w->seed);
			p[i] = malloc(n[i]);
			if (!p[i] || !is_aligned(p[i]))
				fail(w, n[i]);
			else
				fill(p[i], n[i], tag);
		}
		for (int i = 0; i < BATCH; i++)
		{
			if (p[i] && !verify(p[i], n[i], tag))
				fail(w, n[i]);
			free(p[i]);
		}
	}
	return NULL;
}

/* Alloue sans rien liberer : le thread principal verifiera tout apres le join. */
static void	*worker_alloc_only(void *arg)
{
	t_worker		*w = arg;
	unsigned char	tag = (unsigned char)(w->id + 1);

	wait_start();
	for (int i = 0; i < PER_THREAD; i++)
	{
		size_t	n = trand(&w->seed) % 3000 + 1;

		g_cells[w->id][i].size = n;
		g_cells[w->id][i].ptr = malloc(n);
		if (!g_cells[w->id][i].ptr)
			fail(w, n);
		else
			fill(g_cells[w->id][i].ptr, n, tag);
	}
	return NULL;
}

/* Libere les blocs d'un autre thread (ceux du thread principal), en parallele. */
static void	*worker_free_part(void *arg)
{
	t_worker	*w = arg;

	wait_start();
	for (size_t i = (size_t)w->id; i < 4000; i += CFG_THREADS)
	{
		if (!g_ptrs[i] || !verify(g_ptrs[i], g_lens[i], (unsigned char)(i % 250 + 1)))
			fail(w, g_lens[i]);
		free(g_ptrs[i]);
	}
	return NULL;
}

/* Ensemble de travail prive : malloc / realloc / free aleatoires, contenu verifie. */
static void	*worker_workset(void *arg)
{
	t_worker		*w = arg;
	t_slot			slots[32];
	t_slot			*s;
	unsigned char	*np;
	size_t			n;

	memset(slots, 0, sizeof(slots));
	wait_start();
	for (int round = 0; round < 5000; round++)
	{
		s = &slots[trand(&w->seed) % 32];
		n = tsize(&w->seed);
		if (!s->ptr)
		{
			s->tag = (unsigned char)((w->id * 31 + round) % 250 + 1);
			s->ptr = malloc(n);
			s->size = n;
			if (!s->ptr)
				fail(w, n);
			else
				fill(s->ptr, n, s->tag);
		}
		else if (trand(&w->seed) % 2)
		{
			if (!verify(s->ptr, s->size, s->tag))
				fail(w, s->size);
			free(s->ptr);
			s->ptr = NULL;
		}
		else
		{
			size_t	keep = n < s->size ? n : s->size;

			np = realloc(s->ptr, n);
			if (!np)
			{
				fail(w, n);
				continue ;
			}
			if (!verify(np, keep, s->tag))
				fail(w, n);
			s->ptr = np;
			s->size = n;
			fill(np, n, s->tag);
		}
	}
	for (int i = 0; i < 32; i++)
	{
		if (slots[i].ptr && !verify(slots[i].ptr, slots[i].size, slots[i].tag))
			fail(w, slots[i].size);
		free(slots[i].ptr);
	}
	return NULL;
}

/* Blocs echanges entre threads : alloues par l'un, reallocs ou liberes par un autre. */
static void	*worker_exchange(void *arg)
{
	t_worker		*w = arg;
	t_slot			got;
	size_t			idx;
	size_t			n;
	unsigned char	*np;

	wait_start();
	for (int it = 0; it < 10000; it++)
	{
		idx = trand(&w->seed) % SHARED_SLOTS;
		pthread_mutex_lock(&g_slot_lock);
		got = g_shared[idx];
		g_shared[idx].ptr = NULL;
		pthread_mutex_unlock(&g_slot_lock);
		if (got.ptr)
		{
			if (!verify(got.ptr, got.size, got.tag))
				fail(w, got.size);
			if (trand(&w->seed) % 2)
			{
				free(got.ptr);
				continue ;
			}
			n = tsize(&w->seed);
			np = realloc(got.ptr, n);
			if (!np)
			{
				fail(w, n);
				free(got.ptr);
				continue ;
			}
			if (!verify(np, n < got.size ? n : got.size, got.tag))
				fail(w, n);
			got.ptr = np;
			got.size = n;
			fill(np, n, got.tag);
		}
		else
		{
			got.size = tsize(&w->seed);
			got.tag = (unsigned char)((w->id * 29 + it) % 250 + 1);
			got.ptr = malloc(got.size);
			if (!got.ptr)
			{
				fail(w, got.size);
				continue ;
			}
			fill(got.ptr, got.size, got.tag);
		}
		pthread_mutex_lock(&g_slot_lock);
		if (!g_shared[idx].ptr)
		{
			g_shared[idx] = got;
			got.ptr = NULL;
		}
		pthread_mutex_unlock(&g_slot_lock);
		free(got.ptr);
	}
	return NULL;
}

/* Gros blocs en parallele : insertions et retraits de zones LARGE en meme temps. */
static void	*worker_large(void *arg)
{
	t_worker		*w = arg;
	unsigned char	*p[4];
	size_t			n[4];
	unsigned char	tag = (unsigned char)(w->id + 1);

	wait_start();
	for (int it = 0; it < 150; it++)
	{
		for (int i = 0; i < 4; i++)
		{
			n[i] = 150000 + (size_t)w->id * 7919 + (size_t)(it * 4 + i) * 131;
			p[i] = malloc(n[i]);
			if (!p[i])
			{
				fail(w, n[i]);
				continue ;
			}
			p[i][0] = pat(tag, 0);
			p[i][n[i] / 2] = pat(tag, n[i] / 2);
			p[i][n[i] - 1] = pat(tag, n[i] - 1);
		}
		for (int i = 0; i < 4; i++)
		{
			if (p[i] && (p[i][0] != pat(tag, 0) || p[i][n[i] / 2] != pat(tag, n[i] / 2)
					|| p[i][n[i] - 1] != pat(tag, n[i] - 1)))
				fail(w, n[i]);
			free(p[i]);
		}
	}
	return NULL;
}

/* Petits blocs seulement : tous les threads se disputent les memes heaps TINY. */
static void	*worker_tiny(void *arg)
{
	t_worker		*w = arg;
	unsigned char	*p[32];
	size_t			n[32];
	unsigned char	tag = (unsigned char)(w->id + 1);

	wait_start();
	for (int it = 0; it < 1500; it++)
	{
		for (int i = 0; i < 32; i++)
		{
			n[i] = trand(&w->seed) % CFG_TINY_MAX + 1;
			p[i] = malloc(n[i]);
			if (!p[i])
				fail(w, n[i]);
			else
				fill(p[i], n[i], tag);
		}
		for (int i = 31; i >= 0; i--)
		{
			if (p[i] && !verify(p[i], n[i], tag))
				fail(w, n[i]);
			free(p[i]);
		}
	}
	return NULL;
}

/* Chemins d'erreur : un return sans unlock bloquerait tous les autres threads. */
static void	*worker_errors(void *arg)
{
	t_worker		*w = arg;
	unsigned char	tag = (unsigned char)(w->id + 1);

	wait_start();
	for (int it = 0; it < 2500; it++)
	{
		volatile size_t	huge = SIZE_MAX;
		volatile size_t	big = (size_t)1 << 62;
		size_t			n = 24 + (size_t)(it % 100);
		unsigned char	*r = NULL;
		unsigned char	*r2;
		void			*z;

		z = malloc(huge);
		if (z)
			fail(w, huge);
		free(z);
		z = realloc(NULL, big);
		if (z)
			fail(w, big);
		free(z);
		r = malloc(n);
		if (!r)
		{
			fail(w, n);
			continue ;
		}
		fill(r, n, tag);
		if (realloc(r, huge) != NULL || !verify(r, n, tag))
			fail(w, n);
		r2 = realloc(r, 700);
		if (!r2)
		{
			fail(w, 700);
			free(r);
			continue ;
		}
		if (!verify(r2, n, tag))
			fail(w, n);
		free(r2);
		free(NULL);
		free(malloc(0));
		free(realloc(NULL, 0));
#ifndef GLIBC_MODE
		{
			int	local = 0;

			free(&local);
			if (realloc(&local, 10) != NULL)
				fail(w, 10);
		}
#endif
	}
	return NULL;
}

/* Pointeurs invalides en parallele (partie B) : chaque verification doit relacher le verrou. */
#ifndef GLIBC_MODE
static void	*worker_invalid(void *arg)
{
	t_worker		*w = arg;
	unsigned char	*blk;
	unsigned char	tag = (unsigned char)(w->id + 1);
	int				local = 0;

	blk = malloc(50);
	if (!blk)
		return (fail(w, 50), NULL);
	fill(blk, 50, tag);
	wait_start();
	for (int it = 0; it < 3000; it++)
	{
		free(blk + 1);
		free(blk + 8);
		free(blk - 8);
		free(&local);
		free(&g_stop);
		free((void *)1);
		if (realloc(blk + 16, 10) != NULL || realloc(&local, 0) != NULL)
			fail(w, 50);
		if (!verify(blk, 50, tag))
			fail(w, 50);
	}
	free(blk);
	return NULL;
}

/* Capture et analyse show_alloc_mem en boucle pendant que d'autres threads allouent
** et liberent : chaque affichage doit etre coherent (lignes bien formees, Total =
** somme des lignes, adresses croissantes, sections dans l'ordre). Un seul observateur :
** la capture redirige la sortie standard du processus entier. */
static void	*worker_observer(void *arg)
{
	t_worker	*w = arg;
	t_stats		st;

	wait_start();
	while (!__atomic_load_n(&g_stop, __ATOMIC_ACQUIRE))
	{
		st = snapshot();
		if (!(st.has_total && st.coherent && st.sorted && st.cats_ok && st.sum == st.total))
			fail(w, 0);
	}
	return NULL;
}
#endif

static void	*worker_short(void *arg)
{
	t_worker		*w = arg;
	unsigned char	*p[6];
	size_t			n[6];

	for (int i = 0; i < 6; i++)
	{
		n[i] = i == 5 ? 120000 : tsize(&w->seed);
		p[i] = malloc(n[i]);
		if (!p[i])
			fail(w, n[i]);
		else
			fill(p[i], n[i], (unsigned char)(w->id + 1));
	}
	for (int i = 0; i < 6; i++)
	{
		if (p[i] && !verify(p[i], n[i], (unsigned char)(w->id + 1)))
			fail(w, n[i]);
		free(p[i]);
	}
	return NULL;
}

/* =========================== PARTIE A : contrat multi-thread =========================== */

static void	test_cycle(void)
{
	pool_run(worker_cycle, CFG_THREADS);
	pool_report(0, CFG_THREADS, "threads : malloc/remplissage/verification/free par lots (aucun bloc partage, aucun contenu corrompu)");
	clean_check();
}

static void	test_alloc_only(void)
{
	t_bad	bad = {0, 0, 0, 0};

	pool_run(worker_alloc_only, CFG_THREADS);
	pool_report(0, CFG_THREADS, "threads : malloc concurrents, tous non NULL");
	for (int t = 0; t < CFG_THREADS; t++)
		for (int i = 0; i < PER_THREAD; i++)
			note(&bad, g_cells[t][i].ptr != NULL
				&& verify(g_cells[t][i].ptr, g_cells[t][i].size, (unsigned char)(t + 1)),
				g_cells[t][i].size);
	report(&bad, "threads : 12000 blocs de 8 threads relus apres le join : aucun bloc donne deux fois");
	for (int t = 0; t < CFG_THREADS; t++)
		for (int i = 0; i < PER_THREAD; i++)
			free(g_cells[t][i].ptr);
	clean_check();
}

static void	test_free_part(void)
{
	t_bad	bad = {0, 0, 0, 0};

	for (size_t i = 0; i < 4000; i++)
	{
		g_lens[i] = mix_size(i);
		g_ptrs[i] = malloc(g_lens[i]);
		note(&bad, g_ptrs[i] != NULL, g_lens[i]);
		if (g_ptrs[i])
			fill(g_ptrs[i], g_lens[i], (unsigned char)(i % 250 + 1));
	}
	report(&bad, "threads : 4000 blocs alloues par le thread principal");
	pool_run(worker_free_part, CFG_THREADS);
	pool_report(0, CFG_THREADS, "threads : free concurrents de blocs alloues par un autre thread");
	clean_check();
}

static void	test_workset(void)
{
	pool_run(worker_workset, CFG_THREADS);
	pool_report(0, CFG_THREADS, "threads : malloc/realloc/free aleatoires (5000 operations par thread), contenu verifie");
	clean_check();
}

static void	test_exchange(void)
{
	t_bad	bad = {0, 0, 0, 0};

	memset(g_shared, 0, sizeof(g_shared));
	pool_run(worker_exchange, CFG_THREADS);
	pool_report(0, CFG_THREADS, "threads : blocs echanges entre threads (allocation, realloc et free par des threads differents)");
	for (int i = 0; i < SHARED_SLOTS; i++)
	{
		if (g_shared[i].ptr)
			note(&bad, verify(g_shared[i].ptr, g_shared[i].size, g_shared[i].tag), g_shared[i].size);
		free(g_shared[i].ptr);
	}
	report(&bad, "threads : blocs restes dans les emplacements partages encore intacts");
	clean_check();
}

static void	test_large(void)
{
	pool_run(worker_large, CFG_THREADS);
	pool_report(0, CFG_THREADS, "threads : gros blocs LARGE en parallele (mmap/munmap et liste des zones)");
	clean_check();
}

static void	test_tiny(void)
{
	pool_run(worker_tiny, 2 * CFG_THREADS);
	pool_report(0, 2 * CFG_THREADS, "threads : 16 threads se disputent les memes petits blocs TINY");
	clean_check();
}

static void	test_errors(void)
{
	pool_run(worker_errors, CFG_THREADS);
	pool_report(0, CFG_THREADS, "threads : chemins d'erreur concurrents (SIZE_MAX, realloc impossible, free(NULL), malloc(0)...) sans blocage");
	clean_check();
}

static void	test_churn(void)
{
	t_bad	bad = {0, 0, 0, 0};

	for (int wave = 0; wave < 40; wave++)
	{
		pool_run(worker_short, CFG_THREADS);
		for (int i = 0; i < CFG_THREADS; i++)
			note(&bad, g_pool[i].ok, g_pool[i].bad_size);
	}
	report(&bad, "threads : 320 threads courts crees et detruits par vagues de 8");
	clean_check();
}

/* ======================== PARTIE B : specifique au projet ======================== */

#ifndef GLIBC_MODE

static void	test_invalid(void)
{
	pool_run(worker_invalid, CFG_THREADS);
	pool_report(0, CFG_THREADS, "threads : free/realloc de pointeurs invalides en parallele (le verrou est toujours relache)");
	clean_check();
}

static void	test_show_concurrent(void)
{
	int	cyclers = CFG_THREADS - 1;

	reset_go();
	spawn(0, worker_observer);
	for (int i = 1; i <= cyclers; i++)
		spawn(i, worker_cycle);
	release();
	join_range(1, cyclers + 1);
	__atomic_store_n(&g_stop, 1, __ATOMIC_RELEASE);
	join_range(0, 1);
	pool_report(1, cyclers + 1, "threads : 7 threads allouent et liberent, sans erreur");
	pool_report(0, 1,
		"threads : show_alloc_mem lu en boucle pendant ce temps : chaque affichage est coherent (bien forme, Total juste, trie)");
	clean_check();
}

#endif /* GLIBC_MODE */

/* ================================== Lanceur ================================== */

int	main(int argc, char **argv)
{
	static const t_entry	tests[] = {
		{"A1 threads : cycles malloc/free par lots", test_cycle},
		{"A2 threads : malloc concurrents, verification apres le join", test_alloc_only},
		{"A3 threads : free concurrents de blocs d'un autre thread", test_free_part},
		{"A4 threads : malloc/realloc/free aleatoires", test_workset},
		{"A5 threads : blocs echanges entre threads", test_exchange},
		{"A6 threads : gros blocs LARGE", test_large},
		{"A7 threads : contention sur les petits blocs", test_tiny},
		{"A8 threads : chemins d'erreur", test_errors},
		{"A9 threads : creation et destruction de threads", test_churn},
#ifndef GLIBC_MODE
		{"B1 threads : pointeurs invalides en parallele", test_invalid},
		{"B2 threads : show_alloc_mem pendant des allocations", test_show_concurrent},
#endif
	};

	return run_suite("threads (bonus)", tests, sizeof(tests) / sizeof(tests[0]), argc, argv);
}
