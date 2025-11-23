# ONLY MODIFY LINE 2 - LIST YOUR SOURCE FILES
STUDENT_SRCS = chess.c moves.c evaluation.c engine.c board.c opening_book.c board_utils.c

# ------------- DO NOT MODIFY --------------------
GCC = gcc -std=c11 -g -Wall -Wshadow --pedantic -Wvla -Werror
GCC_OPTIMIZED = gcc -std=c11 -O3 -march=native -Wall -Wshadow --pedantic -Wvla -Werror -flto
OUR_SRCS = main.c utils.c
SRCS = $(STUDENT_SRCS) $(OUR_SRCS)
OBJS = $(SRCS:%.c=%.o)
EXECUTABLE = chess

chess_engine: $(OBJS) 
	$(GCC) $(OBJS) -o $(EXECUTABLE)
	./$(EXECUTABLE)

play: $(STUDENT_SRCS) play.c utils.c
	gcc -std=c11 -O3 -march=native -Wall -Wshadow --pedantic -Wvla -flto -Wno-unused-result $(STUDENT_SRCS) play.c utils.c -o play

test:
	gcc -std=c11 -O3 -Wall -Wshadow --pedantic -Wvla -Werror -o test test.c moves.c evaluation.c engine.c board.c opening_book.c utils.c board_utils.c

%.o: %.c
	$(GCC) -c $< -o $@

# Use this recipe to test that your program compiles before submitting
submit: $(SRCS)
	gcc -std=c11 -O3 -Wall -Wshadow --pedantic -Wvla -Werror -o $(EXECUTABLE) $(SRCS)

clean:
	rm -f $(EXECUTABLE) $(OBJS) play test

.PHONY: clean