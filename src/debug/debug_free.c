/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   debug_free.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/30 12:48:06 by gwen              #+#    #+#             */
/*   Updated: 2026/12/30 13:10:26 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "malloc.h"

void	debug_on_free(void *ptr, size_t capacity)
{
	if (g_alloc.config.scribble)
		fill_bytes(ptr, 0x55, capacity);
}

void	trace_free(void *ptr)
{
	if (!g_alloc.config.trace)
		return ;
	write_str(STDERR_FILENO, "free(");
	write_ptr(STDERR_FILENO, ptr);
	write_str(STDERR_FILENO, ")\n");
}
