/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   debug_utils.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/29 12:41:50 by gwen              #+#    #+#             */
/*   Updated: 2026/12/29 13:52:52 by gwen             ###   ########.fr       */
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

static bool	env_flag(const char *name)
{
	char	*value;

	value = getenv(name);
	return (value != NULL && value[0] != '\0' && value[0] != '0');
}

static size_t	parse_count(const char *s)
{
	size_t	n;

	n = 0;
	while (*s >= '0' && *s <= '9')
		n = n * 10 + (size_t)(*s++ - '0');
	return n;
}

void	init_config(void)
{
	t_config	*config;
	char		*value;

	config = &g_alloc.config;
	if (config->initialized)
		return ;
	config->initialized = true;
	config->scribble = env_flag("MALLOC_SCRIBBLE");
	config->trace = env_flag("MALLOC_TRACE");
	config->abort_on_error = env_flag("MALLOC_ABORT");
	value = getenv("MALLOC_FAIL_AFTER");
	if (value)
	{
		config->fail_enabled = true;
		config->fail_after = parse_count(value);
	}
}
