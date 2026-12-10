/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   get_block.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 11:39:45 by gwen              #+#    #+#             */
/*   Updated: 2026/12/10 14:36:04 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../inc/malloc.h"

t_block	*find_free_block(t_heap	*heap, size_t size)
{
	t_block	*block;

	block = heap->blocks;
	while (block)
	{
		if (block->freed && block->size >= size)
			return block;
		block = block->next;
	}
	return NULL;
}

t_block	*find_block(t_heap *heap, void *ptr)
{
	t_block	*block;

	block = heap->blocks;
	while (block)
	{
		if (ptr == block_payload(block))
			return block;
		block = block->next;
	}
	return NULL;
}

// Return the first address of the block (after the header)
void	*block_payload(t_block *block)
{
	return (void *)((char *)block + sizeof(t_block));
}
