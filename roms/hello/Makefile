all: hello.bin

hello.o: hello.s
	ca65 hello.s -o hello.o

hello.bin: hello.o hello.cfg
	ld65 -C hello.cfg -o hello.bin hello.o

clean:
	rm -rf hello.o hello.bin
