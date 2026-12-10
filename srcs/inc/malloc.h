/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   malloc.h                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/02 13:07:04 by gwen              #+#    #+#             */
/*   Updated: 2026/12/10 14:36:44 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef MALLOC_H
# define MALLOC_H

# include <stdio.h>
# include <sys/mman.h>
# include <stdlib.h>
# include <unistd.h>
# include <stdbool.h>
# include "../../libft/libft.h"

/*
Pagesize of 4096 bytes
	TINY  - block < 128 bytes  - heap 16 KB
	SMALL - block < 1024 bytes - heap 128 KB
	LARGE - block > 1024 bytes
*/
# ifdef __linux__
	# define PAGE_SIZE (sysconf(_SC_PAGESIZE) > 0 ? sysconf(_SC_PAGESIZE) : (perror("pagesize"), (exit(EXIT_FAILURE), 0)))
	# define TINY_HEAP_SIZE (4 * PAGE_SIZE)
	# define TINY_BLOCK_SIZE (TINY_HEAP_SIZE / 128)
	# define SMALL_HEAP_SIZE (32 * PAGE_SIZE)
	# define SMALL_BLOCK_SIZE (SMALL_HEAP_SIZE / 128)
# elif defined(__APPLE__)
	# define PAGE_SIZE (getpagesize() > 0 ? getpagesize() : (perror("pagesize"), (exit(EXIT_FAILURE), 0)))
	# define TINY_HEAP_SIZE (4 * PAGE_SIZE)
	# define TINY_BLOCK_SIZE (TINY_HEAP_SIZE / 128)
	# define SMALL_HEAP_SIZE (32 * PAGE_SIZE)
	# define SMALL_BLOCK_SIZE (SMALL_HEAP_SIZE / 128)
# else
	# error "OS not supported."
# endif

typedef struct s_block {
	size_t          size;
	bool            freed;
	struct s_block  *next;
}   t_block;

typedef struct s_heap {
	size_t          size;
	t_block         *blocks;
	struct s_heap   *next;
}   t_heap;

typedef struct s_allocator {
	t_heap  *tiny;
	t_heap  *small;
	t_heap  *large;
}   t_allocator;

extern t_allocator  g_alloc;

t_block	*find_free_block(t_heap *heap, size_t size);
t_block	*find_block(t_heap *heap, void *ptr);
void	*block_payload(t_block *block);

void	*alloc_tiny(size_t size);

void    free(void *ptr);

void    *malloc(size_t size);

void    *realloc(void *ptr, size_t size);

void    show_alloc_mem();

#endif