# Build Instructions

## Quick Start

1. **Clean previous builds:**
   ```bash
   cd toydb
   make clean
   ```

2. **Build all parts:**
   ```bash
   make all
   ```

## Troubleshooting Architecture Mismatch

If you get an error like:
```
i386 architecture of input file is incompatible with i386:x86-64 output
```

This means some object files were compiled for 32-bit while others are 64-bit.

### Solution 1: Clean and rebuild (recommended)
```bash
cd toydb
make clean
cd pflayer && make clean
cd ../amlayer && make clean
cd ..
make all
```

### Solution 2: Force 32-bit compilation
If Solution 1 doesn't work, edit `toydb/Makefile` and uncomment:
```makefile
CFLAGS = -g -DPF_STATS_ENABLED -m32
LDFLAGS = -m32
```

Also edit `pflayer/Makefile`:
```makefile
CFLAGS ?= -g -DPF_STATS_ENABLED -m32
```

And `pflayer/Makefile` pflayer.o rule:
```makefile
pflayer.o: $(OBJ)
	ld -r -m elf_i386 -o pflayer.o $(OBJ)
```

### Solution 3: Force 64-bit compilation
If you want everything 64-bit, ensure all Makefiles use consistent flags without `-m32`.

## Running Tests

After successful build:

```bash
# Part A
./test_partA

# Part B  
./test_partB ../data1/student.txt

# Part C
./test_partC ../data1/student.txt
```

