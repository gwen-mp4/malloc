/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   free.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/02 13:06:57 by gwen              #+#    #+#             */
/*   Updated: 2026/12/21 14:25:06 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "inc/malloc.h"

static void	*free_heap(t_heap *heap, void *ptr)
{
	t_block *block;

	while (heap) {
		block = find_block(heap, ptr);

		if (block && block->freed == false) {
			block->freed = true;
			block->used_size = 0;
			return ptr;
		}
		heap = heap->next;
	}
	return NULL;
}

// My free
void	free(void *ptr)
{
	t_block *block;
	t_heap  *heap;
	t_heap	**link;

	if (ptr == NULL)
		return;
	if (free_heap(g_alloc.tiny, ptr))
		return;
	if (free_heap(g_alloc.small, ptr))
		return;
	link = &g_alloc.large;
	while (*link) {
		heap = *link;
		block = find_block(heap, ptr);
        if (block && block->freed == false) {
			*link = heap->next;
            munmap(heap, heap->size);
            return;
        }
		link = &heap->next;
	}
}
