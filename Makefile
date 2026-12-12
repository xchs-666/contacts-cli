all:contact

contact: main.o contact.o
	gcc -Wall -Wextra build/main.o build/contact.o -o build/contact

main.o: main.c contact.h
	gcc -Wall -Wextra -c main.c -o build/main.o
	
contact.o: contact.c contact.h
	gcc -Wall -Wextra -c contact.c -o build/contact.o
	
clean:
	rm -f build/*.o build/contact


