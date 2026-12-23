/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   large_heap.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/15 10:58:32 by gwen              #+#    #+#             */
/*   Updated: 2026/12/23 11:54:22 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "malloc.h"

static t_heap	*create_large_heap(size_t size)
{
	void	*memory;
	t_heap	*heap;
	t_block	*block;

	memory = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	if (memory == MAP_FAILED)
		return NULL;

	heap = (t_heap *)memory;
	heap->blocks = NULL;
	heap->next = NULL;
	heap->size = size;

	block = (t_block *)((char *)memory + ((sizeof(t_heap) + 15) & ~(size_t)15));
	block->size = size - ((sizeof(t_heap) + 15) & ~(size_t)15) - sizeof(t_block);
	block->used_size = 0;
	block->freed = true;
	block->next = NULL;
	heap->blocks = block;

	heap->next = g_alloc.large;
	g_alloc.large = heap;
	return heap;
}

void	*alloc_large(size_t size)
{
	t_block	*block;
	t_heap	*heap;
	size_t	total_pages_size;
	size_t	header_size;
	size_t	page_size;

	header_size = ((sizeof(t_heap) + 15) & ~(size_t)15) + sizeof(t_block);
	page_size = PAGE_SIZE;
	if (size > SIZE_MAX - header_size
		|| size + header_size > SIZE_MAX - (page_size - 1)) {
		errno = ENOMEM;
		return NULL;
	}
	total_pages_size = ((size + header_size + page_size - 1) / page_size)
		* page_size;
	heap = create_large_heap(total_pages_size);
	if (!heap)
		return NULL;
	block = find_free_block(heap, size);
	if (!block) {
		g_alloc.large = heap->next;
		munmap(heap, heap->size);
		return NULL;
	}
	block->freed = false;
	block->used_size = size;
	return block_payload(block);
}
