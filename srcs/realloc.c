/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   realloc.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/02 13:06:54 by gwen              #+#    #+#             */
/*   Updated: 2026/12/21 11:57:37 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "inc/malloc.h"

// My realloc
void	*realloc(void *ptr, size_t size)
{
	t_heap  *heap;
	t_block *block;

	if (ptr == NULL)
		return malloc(size);
	else if (size == 0) {
		free(ptr);
		return NULL;
	}
	// A reecrire car c'est moche, mais ca marche pour l'instant
	heap = g_alloc.tiny;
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
	heap = g_alloc.small;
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
	heap = g_alloc.large;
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
