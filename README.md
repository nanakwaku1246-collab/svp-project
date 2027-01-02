# Huffman File Compressor

A binary-safe, lossless Huffman file compressor implemented in C and C++.
The implementations use the same `HUF2` file format, so a file produced by
either implementation can be read by the other.

## Features

- Lossless byte-level Huffman compression
- Canonical Huffman codes
- Fixed 272-byte header for format metadata
- CRC-32 integrity check during decompression
- Interoperable C and C++ implementations
- Supports binary files as well as text files

## Project Files

| File | Purpose |
| --- | --- |
| `main.c` | C compressor; reads `input.txt` and writes `output.huf` |
| `decompress.c` | C decompressor; reads `output.huf` and writes `restored.txt` |
| `huffman.cpp` | C++ command-line compressor/decompressor |
| `practice.c` | Small standalone CRC-32 example |
| `input.txt` | Default C-version input file |
| `output.huf` | Compressed C-version output |
| `restored.txt` | C-version decompressed output |

Prebuilt Windows executables (`huffman.exe`, `decompress.exe`, and
`practice.exe`) are included. Source code is still provided for rebuilding.

## Requirements

- Windows with PowerShell or Command Prompt
- GCC/G++ (for example, MSYS2 MinGW)

Check that the compiler is available:

```powershell
gcc --version
g++ --version
```

## Build

Build the C programs:

```powershell
gcc -Wall -Wextra main.c -o huffman.exe
gcc -Wall -Wextra decompress.c -o decompress.exe
```

Build the C++ program:

```powershell
g++ -Wall -Wextra huffman.cpp -o huffcpp.exe
```

Build the CRC practice program:

```powershell
gcc -Wall -Wextra practice.c -o practice.exe
```

## Usage

### C implementation

The C implementation uses fixed file names:

```powershell
.\huffman.exe
.\decompress.exe
```

This compresses `input.txt` into `output.huf`, then restores it as
`restored.txt`. Verify the result:

```powershell
fc.exe /b input.txt restored.txt
```

### C++ implementation

The C++ implementation accepts input and output file names:

```text
huffcpp c|d input output
```

Compress:

```powershell
.\huffcpp.exe c input.txt output.huf
```

Decompress:

```powershell
.\huffcpp.exe d output.huf restored.txt
```

Compare any original file with its restored copy:

```powershell
fc.exe /b input.txt restored.txt
```

### CRC example

```powershell
.\practice.exe
```

This prints the CRC-32 checksum of the literal string `123456789`.

## HUF2 Format

| Field | Size | Description |
| --- | ---: | --- |
| Tag | 4 bytes | ASCII tag `HUF2` |
| Original size | 8 bytes | Uncompressed byte count, little-endian |
| CRC-32 | 4 bytes | CRC-32 of the original data, little-endian |
| Code lengths | 256 bytes | Huffman code length for each byte value |
| Compressed data | Variable | Canonically encoded bits, MSB first |

Padding bits in the final compressed byte are zero-filled.

## How It Works

1. Count the frequency of every byte value.
2. Build a Huffman tree using a priority queue or minimum heap.
3. Assign a binary code length to every symbol.
4. Build canonical codes in symbol and code-length order.
5. Encode the input and write the `HUF2` header and payload.
6. During decompression, read the header, reconstruct canonical codes, decode
   each symbol, and verify CRC-32.

## C/C++ Comparison

- The C implementation reads files incrementally and uses fixed-size arrays,
  a hand-written minimum heap, and fixed file names.
- The C++ implementation loads the input into memory and uses
  `std::priority_queue`, `std::array`, and `std::vector`. It accepts explicit
  input and output paths.
- Both implementations produce and accept the same `HUF2` format.

## Limitations

- The 272-byte header makes very small files larger after compression.
- Highly compressed formats such as JPEG or ZIP may not shrink significantly.
- The C implementation uses fixed input and output names.
- The C++ implementation reads the entire input and may use more memory for
  large files.
- Use binary-safe file paths and files; text-mode conversion is not needed.

## License

No license is currently specified. Add a `LICENSE` file before distributing or
reusing this project.
