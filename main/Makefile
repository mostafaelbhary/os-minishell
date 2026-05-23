
CC = gcc
CFLAGS = -Wall -Wextra -g -std=c99
LDFLAGS = 


FLEX = flex
BISON = bison


LEX_SRC = shell.l
YACC_SRC = shell.y
C_SRCS = main.c execute.c


LEX_OUT = lex.yy.c
YACC_OUT = shell.tab.c
YACC_HDR = shell.tab.h


LEX_OBJ = lex.yy.o
YACC_OBJ = shell.tab.o
C_OBJS = $(C_SRCS:.c=.o)


TARGET = minishell


all: $(TARGET)


$(LEX_OUT): $(LEX_SRC) $(YACC_HDR)
	$(FLEX) $(LEX_SRC)


$(YACC_OUT) $(YACC_HDR): $(YACC_SRC)
	$(BISON) -d $(YACC_SRC)


$(LEX_OBJ): $(LEX_OUT)
	$(CC) $(CFLAGS) -c $(LEX_OUT) -o $(LEX_OBJ)


$(YACC_OBJ): $(YACC_OUT)
	$(CC) $(CFLAGS) -c $(YACC_OUT) -o $(YACC_OBJ)


%.o: %.c shell.h $(YACC_HDR)
	$(CC) $(CFLAGS) -c $< -o $@


$(TARGET): $(LEX_OBJ) $(YACC_OBJ) $(C_OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(LEX_OBJ) $(YACC_OBJ) $(C_OBJS) $(LDFLAGS)


clean:
	rm -f $(TARGET) $(LEX_OUT) $(YACC_OUT) $(YACC_HDR)
	rm -f $(LEX_OBJ) $(YACC_OBJ) $(C_OBJS)
	rm -f *.o


run: $(TARGET)
	./$(TARGET)


help:
	@echo "Minishell Makefile"
	@echo "=================="
	@echo "Targets:"
	@echo "  all     - Build the minishell (default)"
	@echo "  clean   - Remove all build artifacts"
	@echo "  run     - Build and run the minishell"
	@echo "  help    - Show this help message"

.PHONY: all clean run help
