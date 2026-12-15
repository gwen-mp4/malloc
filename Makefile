# **************************************************************************** #
#                                                                              #
#                                                         :::      ::::::::    #
#    Makefile                                           :+:      :+:    :+:    #
#                                                     +:+ +:+         +:+      #
#    By: gwen <gwen@student.42.fr>                  +#+  +:+       +#+         #
#                                                 +#+#+#+#+#+   +#+            #
#    Created: 2026/12/02 13:50:48 by gwen              #+#    #+#              #
#    Updated: 2026/12/15 13:03:00 by gwen             ###   ########.fr        #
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

INC = -I srcs/inc

LIB_DIR = libft/
LIB = $(LIB_DIR)libft.a

SRC_DIR = srcs/
SRC = free.c \
	malloc.c \
	realloc.c \
	utils/get_block.c \
	utils/tiny_heap.c \
	utils/small_heap.c \
	utils/large_heap.c \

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

$(LIB): FORCE
	@make -sC $(LIB_DIR)

FORCE:

clean:
	@$(RM) $(OBJ_DIR)
	@make -sC $(LIB_DIR) clean
	@echo "Cleaned."

fclean: clean
	@$(RM) $(NAME) $(LINK)
	@make -sC $(LIB_DIR) fclean
	@echo "Full cleaned."

re: fclean all

-include $(DEPS)

.PHONY: all clean fclean re