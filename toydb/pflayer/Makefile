#PUBLICDIR= /usr0/cs564/public/project
SRC= buf.c hash.c pf.c
OBJ= buf.o hash.o pf.o
HDR = pftypes.h pf.h 

CFLAGS ?= -g -DPF_STATS_ENABLED

pflayer.o: $(OBJ)
	ld -r -o pflayer.o $(OBJ)

tests: testhash testpf

testpf: testpf.o pflayer.o
	cc -o testpf testpf.o pflayer.o

testhash: testhash.o pflayer.o
	cc -o testhash testhash.o pflayer.o

buf.o: buf.c $(HDR)
	$(CC) $(CFLAGS) -c buf.c -o buf.o

hash.o: hash.c $(HDR)
	$(CC) $(CFLAGS) -c hash.c -o hash.o

pf.o: pf.c $(HDR)
	$(CC) $(CFLAGS) -c pf.c -o pf.o

testhash.o: $(HDR)

testpf.o: $(HDR)

lint: 
	lint $(SRC)

install: pflayer.o

clean:
	rm -f $(OBJ) pflayer.o 

