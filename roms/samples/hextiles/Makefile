all: hextiles.coe

hextiles.o: hextiles.s
	ca65 hextiles.s -o hextiles.o

hextiles.bin: hextiles.o hextiles.cfg
	ld65 -C hextiles.cfg -o hextiles.bin hextiles.o

hextiles.coe: hextiles.bin ../../coe.py
	python3 ../../coe.py hextiles.bin hextiles.coe

clean:
	rm -f hextiles.o hextiles.bin hextiles.coe
