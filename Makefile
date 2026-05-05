# **************************************************************************** #
#                                                                              #
#                                                         :::      ::::::::    #
#    Makefile                                           :+:      :+:    :+:    #
#                                                     +:+ +:+         +:+      #
#    By: mbenzira <mbenzira@student.42.fr>          +#+  +:+       +#+         #
#                                                 +#+#+#+#+#+   +#+            #
#    Created: 2026/03/09 12:38:34 by mbenzira          #+#    #+#              #
#    Updated: 2026/03/17 11:24:04 by mbenzira         ###   ########.fr        #
#                                                                              #
# **************************************************************************** #

CXX = c++
CXXFLAGS = -Wall -Wextra -Werror -std=c++98
INCLUDES = -I./includes

NAME = ircserv
OBJ_DIR = .obj
SRC_DIR = src/
SRCS = $(SRC_DIR)main.cpp \
	$(SRC_DIR)Server.cpp \
	$(SRC_DIR)Client.cpp \
	$(SRC_DIR)Channel.cpp \
	$(SRC_DIR)Command.cpp 
OBJS = $(SRCS:$(SRC_DIR)%.cpp=$(OBJ_DIR)/%.o)

all: $(NAME)

$(NAME): $(OBJS)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(OBJS) -o $(NAME)

$(OBJ_DIR)/%.o: $(SRC_DIR)%.cpp | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

clean:
	rm -rf $(OBJ_DIR)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re