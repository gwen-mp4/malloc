/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   print_heap.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/18 11:34:50 by gwen              #+#    #+#             */
/*   Updated: 2026/12/30 13:03:20 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "malloc.h"

static void	print_block(t_block *block, size_t *total)
{
	void	*start;
	void	*end;

	start = block_payload(block);
	end = (char *)start + block->used_size; // exclusive end address
	write_hex_address(STDOUT_FILENO, start);
	ft_putstr_fd(" - ", STDOUT_FILENO);
	write_hex_address(STDOUT_FILENO, end);
	ft_putstr_fd(" : ", STDOUT_FILENO);
	write_size(STDOUT_FILENO, block->used_size);
	ft_putstr_fd(" bytes\n", STDOUT_FILENO);
	*total += block->used_size;
}

void	print_heap_zone(t_heap *heap, const char *name, size_t *total)
{
	t_block	*block;
	bool	printed;

	printed = false;
	block = heap->blocks;
	while (block) {
		if (!block->freed && block->used_size) {
			if (!printed) {
				ft_putstr_fd((char *)name, STDOUT_FILENO);
				write_hex_address(STDOUT_FILENO, heap);
				ft_putchar_fd('\n', STDOUT_FILENO);
				printed = true;
			}
			print_block(block, total);
		}
		block = block->next;
	}
}

static t_heap	*find_next_heap(t_heap *heap, uintptr_t after)
{
	t_heap	*next;

	next = NULL;
	while (heap) {
		if ((uintptr_t)heap > after
			&& (!next || (uintptr_t)heap < (uintptr_t)next))
			next = heap;
		heap = heap->next;
	}
	return (next);
}

static void	print_heap_list(t_heap *heap, const char *name, size_t *total)
{
	uintptr_t	after;
	t_heap		*next;

	after = 0;
	next = find_next_heap(heap, after);
	while (next) {
		print_heap_zone(next, name, total);
		after = (uintptr_t)next;
		next = find_next_heap(heap, after);
	}
}

void	print_heap_zones(t_heap *tiny, t_heap *small, t_heap *large,
		size_t *total)
{
	print_heap_list(tiny, "TINY : ", total);
	print_heap_list(small, "SMALL : ", total);
	print_heap_list(large, "LARGE : ", total);
}