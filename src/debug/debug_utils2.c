/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   debug_utils2.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/30 13:18:17 by gwen              #+#    #+#             */
/*   Updated: 2026/12/30 13:23:41 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "malloc.h"

// For const char *
void	write_str(int fd, const char *s)
{
    ssize_t ret;

    ret = write(fd, s, ft_strlen(s));
	(void) ret;
}

void	write_ptr(int fd, void *ptr)
{
	if (ptr)
		write_hex_address(fd, ptr);
	else
		write_str(fd, "NULL");
}

// Ignored if MALLOC_ABORT is not defined
void	debug_error(const char *msg, void *ptr)
{
	if (g_alloc.config.abort_on_error)
		fatal(msg, ptr);
}
