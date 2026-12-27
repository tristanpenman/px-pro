all: bios.coe

bios.o: bios.s font.inc
	ca65 bios.s -o bios.o

bios.bin: bios.o bios.cfg
	ld65 -C bios.cfg -o bios.bin bios.o

bios.coe: bios.bin ../coe.py
	python3 ../coe.py bios.bin bios.coe

clean:
	rm -f bios.o bios.bin bios.coe
