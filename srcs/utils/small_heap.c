/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   small_heap.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/15 10:51:49 by gwen              #+#    #+#             */
/*   Updated: 2026/12/18 11:33:01 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../inc/malloc.h"

static t_heap	*create_small_heap()
{
	void	*memory;
	t_heap	*heap;
	t_block	*block;
	size_t	block_size;

	memory = mmap(NULL, SMALL_HEAP_SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	if (memory == MAP_FAILED)
		return NULL;

	heap = (t_heap *)memory;
	heap->blocks = NULL;
	heap->next = NULL;
	heap->size = SMALL_HEAP_SIZE;

	// Round the complete slot (header + payload) up to a 16-byte boundary.
	block_size = (sizeof(t_block) + SMALL_BLOCK_SIZE + 15) & ~(size_t)15;
	block = (t_block *)((char *)memory + ((sizeof(t_heap) + 15) & ~(size_t)15));
	heap->blocks = block;
	for (size_t i = 0; i < SMALL_BLOCK_COUNT; ++i) {
		block->size = SMALL_BLOCK_SIZE;
		block->used_size = 0;
		block->freed = true;
		if (i == SMALL_BLOCK_COUNT - 1)
			block->next = NULL;
		else
			block->next = (t_block *)((char *)block + block_size);
		block = block->next;
	}
	heap->next = g_alloc.small;
	g_alloc.small = heap;
	return heap;
}

void	*alloc_small(size_t size)
{
	t_block	*block;
	t_heap	*heap;

	heap = g_alloc.small;
	while (heap)
	{
		block = find_free_block(heap, size);
		if (block)
		{
			block->freed = false;
			block->used_size = size;
			return block_payload(block);
		}
		heap = heap->next;
	}

	heap = create_small_heap();
	if (!heap)
		return NULL;
	block = find_free_block(heap, size);
	if (!block)
		return NULL;
	block->freed = false;
	block->used_size = size;
	return block_payload(block);
}
