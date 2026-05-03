CC = gcc
CFLAGS = -Wall -ansi -pedantic

assembler: main.o assembler.o pass1.o pass2.o macro.o directive.o instruction.o line_parser.o symbol.o emit.o error.o
	$(CC) $(CFLAGS) main.o assembler.o pass1.o pass2.o macro.o directive.o instruction.o line_parser.o symbol.o emit.o error.o -o assembler

main.o: main.c assembler.h
	$(CC) $(CFLAGS) -c main.c

assembler.o: assembler.c assembler.h asm_internal.h common.h error.h symbol.h emit.h macro.h pass1.h pass2.h
	$(CC) $(CFLAGS) -c assembler.c

pass1.o: pass1.c pass1.h asm_internal.h common.h error.h line_parser.h instruction.h directive.h symbol.h emit.h
	$(CC) $(CFLAGS) -c pass1.c

pass2.o: pass2.c pass2.h asm_internal.h common.h error.h line_parser.h instruction.h symbol.h
	$(CC) $(CFLAGS) -c pass2.c

macro.o: macro.c macro.h common.h error.h instruction.h
	$(CC) $(CFLAGS) -c macro.c

directive.o: directive.c directive.h common.h symbol.h error.h
	$(CC) $(CFLAGS) -c directive.c

instruction.o: instruction.c instruction.h common.h
	$(CC) $(CFLAGS) -c instruction.c

line_parser.o: line_parser.c line_parser.h common.h
	$(CC) $(CFLAGS) -c line_parser.c

symbol.o: symbol.c symbol.h common.h
	$(CC) $(CFLAGS) -c symbol.c

emit.o: emit.c emit.h common.h symbol.h
	$(CC) $(CFLAGS) -c emit.c

error.o: error.c error.h
	$(CC) $(CFLAGS) -c error.c

clean:
	rm -f *.o assembler
