# **************************************************************************** #
#                                                                              #
#                                                         :::      ::::::::    #
#    Makefile                                           :+:      :+:    :+:    #
#                                                     +:+ +:+         +:+      #
#    By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+         #
#                                                 +#+#+#+#+#+   +#+            #
#    Created: 2026/12/02 13:50:48 by gwen              #+#    #+#              #
#    Updated: 2026/12/30 13:45:40 by gwen             ###   ########.fr        #
#                                                                              #
# **************************************************************************** #

# To execute tests: LD_PRELOAD=libft_malloc.so ./a.out

ifeq ($(HOSTTYPE),)
HOSTTYPE := $(shell uname -m)_$(shell uname -s)
endif

NAME = libft_malloc_$(HOSTTYPE).so
LINK = libft_malloc.so

CC = cc
CFLAGS = -Wall -Wextra -Werror -fPIC -MMD -MP
RM = rm -rf

INC = -I inc -I libft

LIB_DIR = libft/
LIB = $(LIB_DIR)libft.a

TEST_DIR = ./test/
TEST_BINS = test_malloc_glibc test_mixed_glibc test_realloc_glibc test_threads_glibc test_malloc test_mixed test_realloc test_threads
TEST_LDFLAGS = -L. -Wl,-rpath,'$$ORIGIN' -lft_malloc

SRC_DIR = src/
SRC = free.c \
	malloc.c \
	realloc.c \
	debug/debug_free.c \
	debug/debug_malloc.c \
	debug/debug_realloc.c \
	debug/debug_utils.c \
	debug/debug_utils2.c \
	debug/debug.c \
	utils/global_init.c \
	utils/get_block.c \
	utils/tiny_heap.c \
	utils/small_heap.c \
	utils/large_heap.c \
	log/print_heap.c \
	log/show_alloc_mem.c \

OBJ_DIR = obj/
OBJS = $(addprefix $(OBJ_DIR), $(SRC:.c=.o))
DEPS = $(OBJS:.o=.d)

all: $(LINK)

$(LINK): $(NAME)
	@ln -sf $(NAME) $(LINK)

$(NAME): $(OBJS) $(LIB)
	@$(CC) -shared $(OBJS) $(LIB) -o $(NAME)
	@echo "$(NAME) compiled"

$(OBJ_DIR)%.o: $(SRC_DIR)%.c
	@mkdir -p $(dir $@)
	@$(CC) $(CFLAGS) $(INC) -c $< -o $@

test_malloc_glibc: $(TEST_DIR)test_malloc.c $(TEST_DIR)test_common.c
	$(CC) -O0 -fno-builtin -Wall -Wextra -Werror -DGLIBC_MODE $(TEST_DIR)test_malloc.c $(TEST_DIR)test_common.c -o $@

test_mixed_glibc: $(TEST_DIR)test_mixed.c $(TEST_DIR)test_common.c
	$(CC) -O0 -fno-builtin -Wall -Wextra -Werror -DGLIBC_MODE $(TEST_DIR)test_mixed.c $(TEST_DIR)test_common.c -o $@

test_realloc_glibc: $(TEST_DIR)test_realloc.c $(TEST_DIR)test_common.c
	$(CC) -O0 -fno-builtin -Wall -Wextra -Werror -DGLIBC_MODE $(TEST_DIR)test_realloc.c $(TEST_DIR)test_common.c -o $@

test_threads_glibc: $(TEST_DIR)test_threads.c $(TEST_DIR)test_common.c
	$(CC) -O0 -fno-builtin -Wall -Wextra -Werror -pthread -DGLIBC_MODE $(TEST_DIR)test_threads.c $(TEST_DIR)test_common.c -o $@

test_malloc: $(TEST_DIR)test_malloc.c $(TEST_DIR)test_common.c $(LINK)
	$(CC) -O0 -fno-builtin -Wall -Wextra -Werror $(TEST_DIR)test_malloc.c $(TEST_DIR)test_common.c $(TEST_LDFLAGS) -o $@

test_mixed: $(TEST_DIR)test_mixed.c $(TEST_DIR)test_common.c $(LINK)
	$(CC) -O0 -fno-builtin -Wall -Wextra -Werror $(TEST_DIR)test_mixed.c $(TEST_DIR)test_common.c $(TEST_LDFLAGS) -o $@

test_realloc: $(TEST_DIR)test_realloc.c $(TEST_DIR)test_common.c $(LINK)
	$(CC) -O0 -fno-builtin -Wall -Wextra -Werror $(TEST_DIR)test_realloc.c $(TEST_DIR)test_common.c $(TEST_LDFLAGS) -o $@

test_threads: $(TEST_DIR)test_threads.c $(TEST_DIR)test_common.c $(LINK)
	$(CC) -O0 -fno-builtin -Wall -Wextra -Werror -pthread $(TEST_DIR)test_threads.c $(TEST_DIR)test_common.c $(TEST_LDFLAGS) -o $@

$(LIB): FORCE
	@make -sC $(LIB_DIR)

FORCE:

clean:
	@$(RM) $(OBJ_DIR) $(TEST_BINS)
	@make -sC $(LIB_DIR) clean
	@echo "Cleaned."

fclean: clean
	@$(RM) $(NAME) $(LINK)
	@make -sC $(LIB_DIR) fclean
	@echo "Full cleaned."

re: fclean all

test: test_malloc_glibc test_mixed_glibc test_realloc_glibc test_threads_glibc test_malloc test_mixed test_realloc test_threads

-include $(DEPS)

.PHONY: all clean fclean re test