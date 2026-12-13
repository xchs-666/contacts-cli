all:contact

contact: main.o contact.o menu.o
	gcc -Wall -Wextra main.o contact.o menu.o -o contact

main.o: main.c contact.h menu.h
	gcc -Wall -Wextra -c main.c -o main.o
	
contact.o: contact.c contact.h
	gcc -Wall -Wextra -c contact.c -o contact.o

menu.o: menu.c contact.h menu.h
	gcc -Wall -Wextra -c menu.c -o menu.o
	
clean:
	rm -f *.o contact


