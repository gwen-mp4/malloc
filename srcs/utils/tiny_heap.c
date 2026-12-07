/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   tiny_heap.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 11:41:10 by gwen              #+#    #+#             */
/*   Updated: 2026/12/07 14:28:09 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../inc/malloc.h"

static t_heap	*create_tiny_heap()
{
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

void	*alloc_tiny(size_t size)
{
	t_block	*block;
	t_heap	*heap;

	heap = g_alloc.tiny;
	while (heap)
	{
		block = find_free_block(heap, size);
		if (block)
		{
			block->freed = false;
			return block_payload(block);
		}
		heap = heap->next;
	}

	heap = create_tiny_heap();
	if (!heap)
		return NULL;
	block = find_free_block(heap, size);
	if (!block)
		return NULL;
	block->freed = false;
	write(2, "tiny block used\n", 17);
	return block_payload(block);
}
