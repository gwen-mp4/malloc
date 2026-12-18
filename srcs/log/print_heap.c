/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   print_heap.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/18 11:34:50 by gwen              #+#    #+#             */
/*   Updated: 2026/12/18 13:11:07 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../inc/malloc.h"

static void	print_block(t_block *block, size_t *total)
{
	void	*start;
	void	*end;

	start = block_payload(block);
	end = (char *)start + block->used_size; // exclusive end address
	write_hex_address(start);
	ft_putstr_fd(" - ", STDOUT_FILENO);
	write_hex_address(end);
	ft_putstr_fd(" : ", STDOUT_FILENO);
	write_size(block->used_size);
	ft_putstr_fd(" bytes\n", STDOUT_FILENO);
	*total += block->used_size;
}

void	print_heap_zone(t_heap *heap, const char *name, size_t *total)
{
	t_block	*block;
	bool	printed;

	printed = false;
	block = heap->blocks;
	while (block)
	{
		if (!block->freed && block->used_size)
		{
			if (!printed)
			{
				ft_putstr_fd((char *)name, STDOUT_FILENO);
				write_hex_address(heap);
				ft_putchar_fd('\n', STDOUT_FILENO);
				printed = true;
			}
			print_block(block, total);
		}
		block = block->next;
	}
}

void	print_heap_list(t_heap *heap, const char *name, size_t *total)
{
	while (heap)
	{
		print_heap_zone(heap, name, total);
		heap = heap->next;
	}
}