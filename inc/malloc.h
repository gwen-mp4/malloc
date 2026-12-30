/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   malloc.h                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/02 13:07:04 by gwen              #+#    #+#             */
/*   Updated: 2026/12/30 13:46:47 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef MALLOC_H
# define MALLOC_H

# include <stdio.h>
# include <sys/mman.h>
# include <stdlib.h>
# include <unistd.h>
# include <stdbool.h>
# include <stdint.h>
# include <errno.h>
# include <pthread.h>
# include "libft.h"

/*
Pagesize of 4096 bytes
	BLOCK_COUNT = number of fixed-size slots in each TINY or SMALL heap
	BLOCK_SIZE  = usable payload size of each slot

	TINY  - 128 blocks of 128 bytes, heap = 6 pages (4096 * 6 = 24576 bytes)
	SMALL - 128 blocks of 1024 bytes, heap = 34 pages (4096 * 34 = 139264 bytes)
	LARGE - block > 1024 bytes, heap = multiple of pagesize (4096 * n)
*/
# ifdef __linux__
	# define PAGE_SIZE (sysconf(_SC_PAGESIZE) > 0 ? sysconf(_SC_PAGESIZE) : (perror("pagesize"), (exit(EXIT_FAILURE), 0)))
	# define TINY_BLOCK_COUNT 128
	# define TINY_BLOCK_SIZE 128
	# define TINY_HEAP_SIZE (6 * PAGE_SIZE)
	# define SMALL_BLOCK_COUNT 128
	# define SMALL_BLOCK_SIZE 1024
	# define SMALL_HEAP_SIZE (34 * PAGE_SIZE)
# elif defined(__APPLE__)
	# define PAGE_SIZE (getpagesize() > 0 ? getpagesize() : (perror("pagesize"), (exit(EXIT_FAILURE), 0)))
	# define TINY_BLOCK_COUNT 128
	# define TINY_BLOCK_SIZE 128
	# define TINY_HEAP_SIZE (6 * PAGE_SIZE)
	# define SMALL_BLOCK_COUNT 128
	# define SMALL_BLOCK_SIZE 1024
	# define SMALL_HEAP_SIZE (34 * PAGE_SIZE)
# else
	# error "OS not supported."
# endif

typedef struct s_block {
	size_t          size;
	size_t          used_size;
	bool            freed;
	struct s_block  *next;
}   t_block;

typedef struct s_heap {
	size_t          size;
	t_block         *blocks;
	struct s_heap   *next;
}   t_heap;

typedef struct s_config {
	bool	initialized;
    bool    scribble;        // MALLOC_SCRIBBLE
    bool    trace;           // MALLOC_TRACE
    bool    abort_on_error;  // MALLOC_ABORT
	bool	fail_enabled;
    size_t  fail_after;      // MALLOC_FAIL_AFTER, 0 = disabled
    size_t  alloc_count;     // counter for fail_after
}	t_config;

typedef struct s_allocator {
	t_heap  	*tiny;
	t_heap  	*small;
	t_heap  	*large;
	t_config	config;
}   t_allocator;

extern t_allocator  	g_alloc;
extern pthread_mutex_t	g_pthread_mutex;

void	write_str(int fd, const char *s);
void	write_ptr(int fd, void *ptr);
void	fill_bytes(void *ptr, unsigned char value, size_t n);
void	debug_error(const char *msg, void *ptr);
bool	env_flag(const char *name);
size_t	parse_count(const char *s);

bool	debug_should_fail(void);
void	fatal(const char *msg, void *ptr);
void	init_config(void);

void	debug_on_alloc(void *ptr, size_t size);
void	trace_malloc(size_t size, void *ptr);

void	trace_free(void *ptr);
void	debug_on_free(void *ptr, size_t capacity);

void	trace_realloc(void *old, size_t size, void *res);

void	write_hex_address(int fd, void *ptr);
void	write_size(int fd, size_t size);
void	print_heap_zones(t_heap *tiny, t_heap *small, t_heap *large,
		size_t *total);
void	print_heap_zone(t_heap *heap, const char *name, size_t *total);
void	show_alloc_mem(void);

t_block	*find_free_block(t_heap *heap, size_t size);
t_block	*find_block(t_heap *heap, void *ptr);
void	*block_payload(t_block *block);

void	*alloc_tiny(size_t size);
void	*alloc_small(size_t size);
void	*alloc_large(size_t size);

void	free_unlocked(void *ptr);
void	free(void *ptr);

void	*malloc_unlocked(size_t size);
void	*malloc(size_t size);

void	*realloc_unlocked(void *ptr, size_t size);
void	*realloc(void *ptr, size_t size);

#endif