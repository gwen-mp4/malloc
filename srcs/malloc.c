/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   malloc.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/02 13:06:47 by gwen              #+#    #+#             */
/*   Updated: 2026/12/10 14:07:01 by gwen             ###   ########.fr       */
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
		return alloc_tiny(size);
	return NULL;
}
