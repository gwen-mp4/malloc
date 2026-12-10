/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   free.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/02 13:06:57 by gwen              #+#    #+#             */
/*   Updated: 2026/12/10 14:38:05 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "inc/malloc.h"

// My free
void	free(void *ptr)
{
	t_block *block;
	t_heap  *heap;

	write(2, "using free\n", 12);
	if (ptr == NULL)
		return;
	heap = g_alloc.tiny;
	while (heap) {
		block = find_block(heap, ptr);
        if (block && block->freed == false) {
            block->freed = true;
            return;
        }
		heap = heap->next;
	}
}
