/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   malloc.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/02 13:06:47 by gwen              #+#    #+#             */
/*   Updated: 2026/12/29 13:07:44 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "malloc.h"

// Private malloc, realloc() will use this
void	*malloc_unlocked(size_t size)
{
	void	*res;

	init_config();
	if (size == 0)
		return NULL;
	if (debug_should_fail())
		return NULL;
	if (size <= (size_t)TINY_BLOCK_SIZE)
		res = alloc_tiny(size);
	else if (size <= (size_t)SMALL_BLOCK_SIZE)
		res = alloc_small(size);
	else
		res = alloc_large(size);
	if (res)
		debug_on_alloc(res, size);
	return res;
}

// Public malloc (thread-safe)
void	*malloc(size_t size)
{
	void	*res;

	pthread_mutex_lock(&g_pthread_mutex);
	res = malloc_unlocked(size);
	trace_malloc(size, res);
	pthread_mutex_unlock(&g_pthread_mutex);
	return res;
}
