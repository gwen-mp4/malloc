/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   debug_utils.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/29 12:41:50 by gwen              #+#    #+#             */
/*   Updated: 2026/12/30 13:46:41 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "malloc.h"

bool	env_flag(const char *name)
{
	char	*value;

	value = getenv(name);
	return (value != NULL && value[0] != '\0' && value[0] != '0');
}

size_t	parse_count(const char *s)
{
	size_t	n;

	n = 0;
	while (*s >= '0' && *s <= '9')
		n = n * 10 + (size_t)(*s++ - '0');
	return n;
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
