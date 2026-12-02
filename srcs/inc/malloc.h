/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   malloc.h                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/02 13:07:04 by gwen              #+#    #+#             */
/*   Updated: 2026/12/02 15:45:24 by gwen             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef MALLOC_H
# define MALLOC_H

# include <stdio.h>
# include <sys/mman.h>
# include <stdlib.h>
# include <stdio.h>
# include <unistd.h>

# ifdef __linux__
    # define PAGE_SIZE (sysconf(_SC_PAGESIZE) > 0 ? sysconf(_SC_PAGESIZE) : (perror("pagesize"), (exit(EXIT_FAILURE), 0)))
    # define TINY_HEAP_SIZE (4 * PAGE_SIZE)
    # define SMALL_HEAP_SIZE (32 * PAGE_SIZE)
# elif defined(__APPLE__)
    # define PAGE_SIZE (getpagesize() > 0 ? getpagesize() : (perror("pagesize"), (exit(EXIT_FAILURE), 0)))
    # define TINY_HEAP_SIZE (4 * PAGE_SIZE)
    # define SMALL_HEAP_SIZE (32 * PAGE_SIZE)
# else
    # error "OS not supported."
# endif

void    free(void *ptr);
void    *malloc(size_t size);
void    *realloc(void *ptr, size_t size);
void    show_alloc_mem();

#endif