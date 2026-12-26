/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   show_alloc_mem.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/17 12:38:18 by gwen              #+#    #+#             */
/*   Updated: 2026/12/26 12:35:04 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "malloc.h"

void	write_hex_address(void *ptr)
{
	char		buffer[sizeof(uintptr_t) * 2 + 1]; // 16 on 64-bits
	uintptr_t	address;
	char		*digit;

	address = (uintptr_t)ptr;
	digit = buffer + sizeof(buffer); // digit is now at the end of the array
	while (address) {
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
	do {
		*--digit = '0' + size % 10;
		size /= 10;
	} while (size);
	write(STDOUT_FILENO, digit, buffer + sizeof(buffer) - digit);
}


void	show_alloc_mem(void)
{
	size_t	total;

	pthread_mutex_lock(&g_pthread_mutex);
	total = 0;
	print_heap_zones(g_alloc.tiny, g_alloc.small, g_alloc.large, &total);
	ft_putstr_fd("Total : ", STDOUT_FILENO);
	write_size(total);
	ft_putstr_fd(" bytes\n", STDOUT_FILENO);
	pthread_mutex_unlock(&g_pthread_mutex);
}
