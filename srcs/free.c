/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   free.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/02 13:06:57 by gwen              #+#    #+#             */
/*   Updated: 2026/12/15 12:50:44 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "inc/malloc.h"

// My free
void	free(void *ptr)
{
	t_block *block;
	t_heap  *heap;

	if (ptr == NULL)
		return;
	// A reecrire car c'est moche, mais ca marche pour l'instant
	heap = g_alloc.tiny;
	while (heap) {
		block = find_block(heap, ptr);
        if (block && block->freed == false) {
            block->freed = true;
            return;
        }
		heap = heap->next;
	}
	heap = g_alloc.small;
	while (heap) {
		block = find_block(heap, ptr);
        if (block && block->freed == false) {
            block->freed = true;
            return;
        }
		heap = heap->next;
	}
}
