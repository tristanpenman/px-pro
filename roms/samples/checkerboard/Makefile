all: checkerboard.coe

checkerboard.o: checkerboard.s
	ca65 checkerboard.s -o checkerboard.o

checkerboard.bin: checkerboard.o checkerboard.cfg
	ld65 -C checkerboard.cfg -o checkerboard.bin checkerboard.o

checkerboard.coe: checkerboard.bin ../../coe.py
	python3 ../../coe.py checkerboard.bin checkerboard.coe

clean:
	rm -f checkerboard.o checkerboard.bin
