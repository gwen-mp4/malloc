/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   show_alloc_mem.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/17 12:38:18 by gwen              #+#    #+#             */
/*   Updated: 2026/12/18 11:46:05 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../inc/malloc.h"

void	write_hex_address(void *ptr)
{
	char		buffer[sizeof(uintptr_t) * 2 + 1];
	uintptr_t	address;
	char		*digit;

	address = (uintptr_t)ptr;
	digit = buffer + sizeof(buffer);
	while (address)
	{
		*--digit = "0123456789ABCDEF"[address % 16];
		address /= 16;
	}
	if (digit == buffer + sizeof(buffer))
		*--digit = '0';
	ft_putstr_fd("0x", STDOUT_FILENO);
	write(STDOUT_FILENO, digit, buffer + sizeof(buffer) - digit);
}

void	write_size(size_t size)
{
	char	buffer[sizeof(size_t) * 3 + 1];
	char	*digit;

	digit = buffer + sizeof(buffer);
	do
	{
		*--digit = '0' + size % 10;
		size /= 10;
	} while (size);
	write(STDOUT_FILENO, digit, buffer + sizeof(buffer) - digit);
}


void	show_alloc_mem(void)
{
	size_t	total;

	total = 0;
	print_heap_list(g_alloc.tiny, "TINY : ", &total);
	print_heap_list(g_alloc.small, "SMALL : ", &total);
	print_heap_list(g_alloc.large, "LARGE : ", &total);
	ft_putstr_fd("Total : ", STDOUT_FILENO);
	write_size(total);
	ft_putstr_fd(" bytes\n", STDOUT_FILENO);
}
