/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   debug_malloc.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/30 12:44:54 by gwen              #+#    #+#             */
/*   Updated: 2026/12/30 13:01:22 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "malloc.h"

void	debug_on_alloc(void *ptr, size_t size)
{
	g_alloc.config.alloc_count++;
	if (g_alloc.config.scribble)
		fill_bytes(ptr, 0xAA, size);
}

void	trace_malloc(size_t size, void *ptr)
{
	if (!g_alloc.config.trace)
		return ;
    write_str(STDERR_FILENO, "malloc(");
	write_size(STDERR_FILENO, size);
	write_str(STDERR_FILENO, ") = ");
	if (ptr)
		write_hex_address(STDERR_FILENO, ptr);
	else
		write_str(STDERR_FILENO, "NULL");
	write_str(STDERR_FILENO, "\n");
}
