all: hello.coe

hello.o: hello.s
	ca65 hello.s -o hello.o

hello.bin: hello.o hello.cfg
	ld65 -C hello.cfg -o hello.bin hello.o

hello.coe: hello.bin ../../coe.py
	python3 ../../coe.py hello.bin hello.coe

clean:
	rm -rf hello.o hello.bin
