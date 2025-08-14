# Assignment 1
# Overview
This assignment contains two programs:
1. **Q1: File Reversal Utility** – Reads an input file and writes a reversed version of its contents according to the selected mode.  
2. **Q2: File & Permission Verification** – Verifies file existence, readability, and permission correctness.
All output files from Q1 are stored inside a directory named `Assignment1`.
---

# Q1: File Reversal Utility
# Modes:
-**Flag 0 – Block-wise reversal**  
  - Reverses each block’s contents and outputs the blocks in reverse order.
  - **Arguments:** `<block_size>` in bytes.
  
-**Flag 1 – Full file reversal**  
  - Reverses the entire file from first byte to last byte.
  
-**Flag 2 – Partial range reversal**  
  - Reverses three sections in this order:  
    1. From start of file to `start` offset (**reversed**)  
    2. From `start` to `end` (**copied as-is**)  
    3. From `end+1` to end of file (**reversed**)  
  - **Arguments:** `<start> <end>` (in bytes, zero-based).

# Compilation:
```bash
g++ assignment1.cpp -o reverse

Q2: File & Permission Verification

This program verifies:

Both files exist.

Both files are readable.

Both files meet required permission criteria.

If any check fails, it prints an error message and exits with a non-zero status.

Compilation:
g++ assignment2.cpp -o verify

Usage:
./verify <file1> <file2>

Example:
./verify original.txt reversed.txt
