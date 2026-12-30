/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   debug_realloc.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/30 12:49:04 by gwen              #+#    #+#             */
/*   Updated: 2026/12/30 13:14:28 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "malloc.h"

void	trace_realloc(void *old, size_t size, void *res)
{
	if (!g_alloc.config.trace)
		return ;
	write_str(STDERR_FILENO, "realloc(");
	write_ptr(STDERR_FILENO, old);
	write_str(STDERR_FILENO, ", ");
	write_size(STDERR_FILENO, size);
	write_str(STDERR_FILENO, ") = ");
	write_ptr(STDERR_FILENO, res);
	write_str(STDERR_FILENO, "\n");
}
