/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   free.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/02 13:06:57 by gwen              #+#    #+#             */
/*   Updated: 2026/12/07 14:15:54 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "inc/malloc.h"

void    free(void *ptr)
{
    t_block *block;
    t_heap  *heap;

    write(2, "using free\n", 12);
    if (ptr == NULL)
        return;
    heap = g_alloc.tiny;
    while (heap) {
        block = heap->blocks;

        while (block) {
            if (ptr == block_payload(block)) {
                if (block->freed == false)
                    block->freed = true;
                return;
            }
            block = block->next;
        }
        heap = heap->next;
    }
}
