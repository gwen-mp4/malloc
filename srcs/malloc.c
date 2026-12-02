/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   malloc.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/02 13:06:47 by gwen              #+#    #+#             */
/*   Updated: 2026/12/02 14:02:10 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "inc/malloc.h"

void    *malloc(size_t size)
{
    void	*res;
	res = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	if (res == MAP_FAILED)
		return NULL;

	return res;
}

int	main() {
	char	*buf = malloc(20);
	if (buf == NULL)
		return 1;
	for (int i = 0; i < 20; i++) {
		buf[i] = i + 1;
	}
	for (int i = 0; i < 20; i++) {
		printf("%d ", i);
	}
	return 0;
}