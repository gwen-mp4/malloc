# **************************************************************************** #
#                                                                              #
#                                                         :::      ::::::::    #
#    Makefile                                           :+:      :+:    :+:    #
#                                                     +:+ +:+         +:+      #
#    By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+         #
#                                                 +#+#+#+#+#+   +#+            #
#    Created: 2026/12/02 13:50:48 by gwen              #+#    #+#              #
#    Updated: 2026/12/18 12:36:38 by gwen             ###   ########.fr        #
#                                                                              #
# **************************************************************************** #

# To execute tests: LD_PRELOAD=libft_malloc.so ./a.out

ifeq ($(HOSTTYPE),)
HOSTTYPE := $(shell uname -m)_$(shell uname -s)
endif

COLOUR_YELLOW = $(shell tput setaf 3 2>/dev/null)
COLOUR_END    = $(shell tput sgr0 2>/dev/null)

NAME = libft_malloc_$(HOSTTYPE).so
LINK = libft_malloc.so

CC = cc
CFLAGS = -Wall -Wextra -Werror -fPIC -MMD -MP
RM = rm -rf

INC = -I srcs/inc

LIB_DIR = libft/
LIB = $(LIB_DIR)libft.a

TEST_DIR = srcs/test/
TEST_BINS = test_runner test_stress_runner test_show_runner
TEST_LDFLAGS = -L. -Wl,-rpath,'$$ORIGIN' -lft_malloc

SRC_DIR = srcs/
SRC = free.c \
	malloc.c \
	realloc.c \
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

test_runner: $(TEST_DIR)test.c $(LINK)
	$(CC) $< $(TEST_LDFLAGS) -o $@

test_stress_runner: $(TEST_DIR)test_stress.c $(LINK)
	$(CC) $< $(TEST_LDFLAGS) -o $@

test_show_runner: $(TEST_DIR)test_show.c $(LINK)
	$(CC) $< $(TEST_LDFLAGS) -o $@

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

test: $(TEST_BINS)
	@echo "$(COLOUR_YELLOW)Running ./test_runner...$(COLOUR_END)"
	LD_PRELOAD=./$(LINK) ./test_runner
	@echo "$(COLOUR_YELLOW)Running ./test_stress_runner...$(COLOUR_END)"
	LD_PRELOAD=./$(LINK) ./test_stress_runner
	@echo "$(COLOUR_YELLOW)Running ./test_show_runner...$(COLOUR_END)"
	LD_PRELOAD=./$(LINK) ./test_show_runner

-include $(DEPS)

.PHONY: all clean fclean re test