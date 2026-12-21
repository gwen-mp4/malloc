/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   realloc.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/02 13:06:54 by gwen              #+#    #+#             */
/*   Updated: 2026/12/21 14:21:13 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "inc/malloc.h"

static void	*realloc_heap(t_heap *heap, void *ptr, size_t size)
{
	t_block *block;

	while (heap) {
		block = find_block(heap, ptr);

		if (block && block->freed == false) {
			if (block->size >= size) {
				block->used_size = size;
				return ptr;
			}
			else {
				void	*new_ptr = malloc(size);
				if (!new_ptr)
					return NULL;
				ft_memcpy(new_ptr, ptr, block->used_size);
				free(ptr);
				return new_ptr;
			}
		}
		heap = heap->next;
	}
	return NULL;
}

// My realloc
void	*realloc(void *ptr, size_t size)
{
	void	*result;

	if (ptr == NULL)
		return malloc(size);
	else if (size == 0) {
		free(ptr);
		return NULL;
	}
	result = realloc_heap(g_alloc.tiny, ptr, size);
	if (result)
		return result;
	result = realloc_heap(g_alloc.small, ptr, size);
	if (result)
		return result;
	result = realloc_heap(g_alloc.large, ptr, size);
	if (result)
		return result;
	return NULL;
}
