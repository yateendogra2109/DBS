a.out : am.o amfns.o amsearch.o aminsert.o amstack.o amglobals.o ../pflayer/pflayer.o main.o amscan.o amprint.o
	cc am.o amfns.o amsearch.o aminsert.o  amstack.o amglobals.o ../pflayer/pflayer.o main.o amscan.o amprint.o 

CFLAGS = -g

amlayer.o : am.o amfns.o amsearch.o aminsert.o amstack.o amglobals.o amscan.o amprint.o
	ld -r am.o amfns.o amsearch.o aminsert.o  amstack.o amglobals.o amscan.o amprint.o  -o amlayer.o

am.o : am.c am.h pf.h
	cc $(CFLAGS) -c am.c

amfns.o : amfns.c am.h pf.h
	cc $(CFLAGS) -c amfns.c

amsearch.o : amsearch.c am.h pf.h
	cc $(CFLAGS) -c amsearch.c

aminsert.o : aminsert.c am.h pf.h
	cc $(CFLAGS) -c aminsert.c

amscan.o : amscan.c am.h pf.h
	cc $(CFLAGS) -c amscan.c

amstack.o : amstack.c am.h pf.h
	cc $(CFLAGS) -c amstack.c

amglobals.o : amglobals.c am.h
	cc $(CFLAGS) -c amglobals.c

amprint.o : amprint.c am.h pf.h 
	cc $(CFLAGS) -c amprint.c
	
main.o : main.c am.h pf.h 
	cc $(CFLAGS) -c main.c

clean:
	rm -f *.o amlayer.o a.out


