# Makefile for DBS Assignment
# Compiles all parts: A (buffering), B (slotted-page), C (index evaluation)

# Compiler and flags
# Use 64-bit compilation (remove -m32 if 32-bit libraries not available)
CC = cc
CFLAGS = -g -DPF_STATS_ENABLED
LDFLAGS = 

# Part A: Buffer management test
test_partA: pflayer/pf_stats.o pflayer/pflayer.o test_partA.o
	@echo "Linking test_partA..."
	$(CC) -o test_partA pflayer/pf_stats.o pflayer/pflayer.o test_partA.o $(LDFLAGS)
	@echo "test_partA created successfully"

# Part B: Slotted-page test
test_partB: slotted_page.o test_partB.o pflayer/pflayer.o pflayer/pf_stats.o
	@echo "Linking test_partB..."
	$(CC) -o test_partB pflayer/pf_stats.o pflayer/pflayer.o slotted_page.o test_partB.o $(LDFLAGS)
	@echo "test_partB created successfully"

# Part C: Index evaluation test
test_partC: amlayer/amlayer.o test_partC.o pflayer/pflayer.o pflayer/pf_stats.o
	@echo "Linking test_partC..."
	$(CC) -o test_partC pflayer/pf_stats.o pflayer/pflayer.o amlayer/amlayer.o test_partC.o $(LDFLAGS)
	@echo "test_partC created successfully"

# Object files
pflayer/pf_stats.o: pflayer/pf_stats.c pflayer/pf_stats.h pflayer/pf.h
	cd pflayer && $(CC) $(CFLAGS) -c pf_stats.c -o pf_stats.o

pflayer/pflayer.o:
	cd pflayer && $(MAKE) clean && $(MAKE) pflayer.o CFLAGS="-g -DPF_STATS_ENABLED"

amlayer/amlayer.o:
	cd amlayer && $(MAKE) clean 2>/dev/null || true && $(MAKE) amlayer.o

slotted_page.o: slotted_page.c slotted_page.h pflayer/pf.h
	@echo "Compiling slotted_page.o..."
	$(CC) $(CFLAGS) -I. -Ipflayer -c slotted_page.c

test_partA.o: test_partA.c pflayer/pf.h pflayer/pf_stats.h
	@echo "Compiling test_partA.o..."
	$(CC) $(CFLAGS) -I. -Ipflayer -c test_partA.c

test_partB.o: test_partB.c pflayer/pf.h slotted_page.h
	@echo "Compiling test_partB.o..."
	$(CC) $(CFLAGS) -I. -Ipflayer -c test_partB.c

test_partC.o: test_partC.c pflayer/pf.h pflayer/pf_stats.h amlayer/am.h amlayer/testam.h
	@echo "Compiling test_partC.o..."
	$(CC) $(CFLAGS) -I. -Ipflayer -Iamlayer -c test_partC.c

# Clean
clean:
	rm -f *.o test_partA test_partB test_partC
	rm -f *.csv *.dat *.0
	cd pflayer && $(MAKE) clean 2>/dev/null || true
	cd amlayer && $(MAKE) clean 2>/dev/null || true

# All tests - ensure object files are built first
all: test_partA test_partB test_partC
	@echo ""
	@echo "=========================================="
	@echo "Build complete! Executables created:"
	@echo "  - test_partA"
	@echo "  - test_partB"
	@echo "  - test_partC"
	@echo "=========================================="

.PHONY: clean all

