/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   debug.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/29 12:40:42 by gwen              #+#    #+#             */
/*   Updated: 2026/12/30 13:01:42 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "malloc.h"

bool	debug_should_fail(void)
{
	t_config	*config;

	config = &g_alloc.config;
	return (config->fail_enabled && config->alloc_count >= config->fail_after);
}

void	fatal(const char *msg, void *ptr)
{
	write_str(STDERR_FILENO, "libft_malloc: ");
	write_str(STDERR_FILENO, msg);
	write_str(STDERR_FILENO, " ");
	write_hex_address(STDERR_FILENO, ptr);
	write_str(STDERR_FILENO, "\n");
	abort();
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
