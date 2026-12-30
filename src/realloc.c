/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   realloc.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/02 13:06:54 by gwen              #+#    #+#             */
/*   Updated: 2026/12/30 13:39:32 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "malloc.h"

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
				void	*new_ptr = malloc_unlocked(size);
				if (!new_ptr)
					return NULL;
				ft_memcpy(new_ptr, ptr, block->used_size);
				free_unlocked(ptr);
				return new_ptr;
			}
		}
		heap = heap->next;
	}
	return NULL;
}

void	*realloc_unlocked(void *ptr, size_t size)
{
	void	*result;

	if (ptr == NULL)
		return malloc_unlocked(size);
	else if (size == 0) {
		free_unlocked(ptr);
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
	debug_error("realloc(): invalid pointer", ptr);
	return NULL;
}

// realloc() uses private and public malloc/free to avoid nested mutex lock
void	*realloc(void *ptr, size_t size)
{
	void	*res;

	pthread_mutex_lock(&g_pthread_mutex);
	init_config();
	if (ptr == NULL)
		res = malloc_unlocked(size);
	else if (size == 0) {
		free_unlocked(ptr);
		res = NULL;
	}
	else
		res = realloc_unlocked(ptr, size);
	trace_realloc(ptr, size, res);
	pthread_mutex_unlock(&g_pthread_mutex);
	return res;
}
