/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   free.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/02 13:06:57 by gwen              #+#    #+#             */
/*   Updated: 2026/12/23 12:31:44 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "malloc.h"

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

// Private free, realloc() will use this
void	free_unlocked(void *ptr)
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

// Public free (thread-safe)
void	free(void *ptr)
{
	pthread_mutex_lock(&g_pthread_mutex);
	free_unlocked(ptr);
	pthread_mutex_unlock(&g_pthread_mutex);
}
