CC = gcc
CFLAGS = -Wall -Wextra -g

DEBUG ?= 0
ifeq ($(DEBUG),1)
CFLAGS += -DDEBUG
endif

DEBUG_GDB ?= 0
ifeq ($(DEBUG_GDB),2)
CFLAGS += -DDEBUG_GDB
endif

all:contact

contact: main.o contact.o menu.o
	$(CC) $(CFLAGS) -o $@ $^

main.o: main.c contact.h menu.h
	$(CC) $(CFLAGS) -c $< -o $@
	
contact.o: contact.c contact.h
	$(CC) $(CFLAGS) -c $< -o $@

menu.o: menu.c contact.h menu.h
	$(CC) $(CFLAGS) -c $< -o $@
	
clean:
	rm -f *.o contact


