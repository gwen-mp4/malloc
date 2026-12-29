/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   debug.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/29 12:40:42 by gwen              #+#    #+#             */
/*   Updated: 2026/12/29 13:16:30 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "malloc.h"

bool	debug_should_fail(void)
{
	t_config	*config;

	config = &g_alloc.config;
	return (config->fail_enabled && config->alloc_count >= config->fail_after);
}

void	fill_bytes(void *ptr, unsigned char value, size_t n)
{
	unsigned char	*bytes;
	size_t			i;

	bytes = (unsigned char *)ptr;
	i = 0;
	while (i < n)
		bytes[i++] = value;
}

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
    write_str(2, "malloc(");
	write_size(2, size);
	write_str(2, ") = ");
	if (ptr)
		write_hex_address(2, ptr);
	else
		write_str(2, "NULL");
	write_str(2, "\n");
}

void	fatal(const char *msg, void *ptr)
{
	write_str(2, "libft_malloc: ");
	write_str(2, msg);
	write_str(2, " ");
	write_hex_address(2, ptr);
	write_str(2, "\n");
	abort();
}
