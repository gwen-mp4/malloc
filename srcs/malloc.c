/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   malloc.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/02 13:06:47 by gwen              #+#    #+#             */
/*   Updated: 2026/12/03 14:03:45 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "inc/malloc.h"

static t_heap	*create_tiny_heap() {
	void	*memory;
	t_heap	*heap;
	t_block	*block;
	size_t	block_size;

	memory = mmap(NULL, TINY_HEAP_SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	if (memory == MAP_FAILED)
		return NULL;

	heap = (t_heap *)memory;
	heap->blocks = NULL;
	heap->next = NULL;
	heap->size = TINY_HEAP_SIZE;

	block_size = (TINY_HEAP_SIZE - sizeof(t_heap)) / 128;	// Size of a block without counting the heap header
	block = (t_block *)((char *)memory + sizeof(t_heap));	// Skipping the heap header (metadata) to move to the first block
	heap->blocks = block;
	for (size_t i = 0; i < 128; ++i) {
		block->size = block_size - sizeof(t_block);		// Same here, skipping the block header to get the usable block
		block->freed = true;
		if (i == 127)
			block->next = NULL;
		else
			block->next = (t_block *)((char *)block + block_size);	// Moving to the next block at 128 bytes
		block = block->next;
	}
	heap->next = g_alloc.tiny;
	g_alloc.tiny = heap;
	return heap;
}

void    *malloc(size_t size) {
    void		*res;
	// t_block		*block;
	// t_heap		*heap;
	// t_allocator	*alloc;

	if (!size)
		return NULL;
	if (size >= 1 && size <= (size_t)TINY_HEAP_SIZE) {
		if (g_alloc.tiny == NULL) {
			res = mmap(NULL, TINY_HEAP_SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
			if (res == MAP_FAILED)
				return NULL;
			printf("tiny block used.");
		}
		// heap = alloc->tiny;
	}
	// else if (size > (size_t)TINY_HEAP_SIZE + 1 && size <= (size_t)SMALL_HEAP_SIZE)
	// 	alloc->small->size = size;
	// else
	// 	alloc->large->size = size;

	return res;
}

int	main() {
	char	*buf = malloc(20);
	if (buf == NULL)
		return 1;
	for (int i = 0; i < 20; i++) {
		buf[i] = i + 1;
	}
	for (int i = 0; i < 20; i++) {
		printf("%d ", i);
	}
	return 0;
}