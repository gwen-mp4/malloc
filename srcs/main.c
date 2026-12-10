/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/07 13:55:44 by gwen              #+#    #+#             */
/*   Updated: 2026/12/10 14:41:15 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "inc/malloc.h"

int	main(void)
{
	char	*ptr;
	char	*resized;
	char	*first;
	char	*second;
	char	*reused;

	ptr = malloc(20);
	if (ptr == NULL)
	{
		printf("Test malloc: FAIL\n");
		return (1);
	}
	for (int i = 0; i < 20; i++)
		ptr[i] = 'A' + i % 26;
	printf("Test malloc: OK\n");

	resized = realloc(ptr, 10);
	if (resized == ptr && resized[0] == 'A' && resized[9] == 'J')
		printf("Test realloc shrink: OK\n");
	else
		printf("Test realloc shrink: FAIL\n");

	resized = realloc(resized, 100);
	if (resized != NULL && resized[0] == 'A')
		printf("Test realloc grow in place: OK\n");
	else
		printf("Test realloc grow in place: FAIL\n");

	free(resized);
	printf("Test free: OK\n");

	ptr = realloc(NULL, 20);
	if (ptr != NULL)
		printf("Test realloc NULL pointer: OK\n");
	else
		printf("Test realloc NULL pointer: FAIL\n");
	ptr = realloc(ptr, 0);
	if (ptr == NULL)
		printf("Test realloc zero size: OK\n");
	else
		printf("Test realloc zero size: FAIL\n");

	first = malloc(20);
	second = malloc(20);
	if (first == NULL || second == NULL)
		return (1);
	free(first);
	reused = malloc(20);
	if (reused == first)
		printf("Test malloc reuse after free: OK\n");
	else
		printf("Test malloc reuse after free: FAIL\n");
	free(second);
	free(reused);
	return (0);
}
