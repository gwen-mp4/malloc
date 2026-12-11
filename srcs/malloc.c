/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   malloc.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/02 13:06:47 by gwen              #+#    #+#             */
/*   Updated: 2026/12/11 13:52:24 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "inc/malloc.h"

t_allocator	g_alloc = {0};

// My alloc
void	*malloc(size_t size)
{
	if (size == 0)
		return NULL;
	if (size <= (size_t)TINY_BLOCK_SIZE)
	{
		// Round the requested size up to a 16-byte boundary.
		size = (size + 15) & ~(size_t)15;
		return alloc_tiny(size);
	}
	return NULL;
}
