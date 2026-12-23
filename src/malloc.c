/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   malloc.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/02 13:06:47 by gwen              #+#    #+#             */
/*   Updated: 2026/12/23 12:30:13 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "malloc.h"

// Private malloc, realloc() will use this
void	*malloc_unlocked(size_t size)
{
	if (size == 0)
		return NULL;
	if (size <= (size_t)TINY_BLOCK_SIZE)
		return alloc_tiny(size);
	else if (size <= (size_t)SMALL_BLOCK_SIZE)
		return alloc_small(size);
	else
		return alloc_large(size);
}

// Public malloc (thread-safe)
void	*malloc(size_t size)
{
	void	*res;

	pthread_mutex_lock(&g_pthread_mutex);
	res = malloc_unlocked(size);
	pthread_mutex_unlock(&g_pthread_mutex);
	return res;
}
