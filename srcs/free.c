/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   free.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/02 13:06:57 by gwen              #+#    #+#             */
/*   Updated: 2026/12/18 11:30:20 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "inc/malloc.h"

// My free
void	free(void *ptr)
{
	t_block *block;
	t_heap  *heap;
	t_heap	**link;

	if (ptr == NULL)
		return;
	// A reecrire car c'est moche, mais ca marche pour l'instant
	heap = g_alloc.tiny;
	while (heap) {
		block = find_block(heap, ptr);
        if (block && block->freed == false) {
            block->freed = true;
			block->used_size = 0;
            return;
        }
		heap = heap->next;
	}
	heap = g_alloc.small;
	while (heap) {
		block = find_block(heap, ptr);
        if (block && block->freed == false) {
            block->freed = true;
			block->used_size = 0;
            return;
        }
		heap = heap->next;
	}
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
