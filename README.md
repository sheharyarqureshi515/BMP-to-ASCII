# BMP to ASCII in C

This converter reads an uncompressed, 1-bit Windows BMP one row at a time. It turns each pixel into a pair of characters, prints the picture in the terminal and saves the same text to `output.txt`. It uses the C standard library and a fixed row buffer.

![Enlarged detail of the sample bitmap spelling Hi beside the same pixels rendered using hash marks](docs/bitmap-preview.png)

[Source code](src/main.c) · [Sample bitmap](input.bmp) · [Full text output](docs/example-output.txt) · [Tests](tests/test_bitmap.py)

## Try the sample

Open a terminal in the folder containing `input.bmp`. On Windows with GCC installed, run these commands in PowerShell.

~~~powershell
gcc -std=c11 -Wall -Wextra -O2 src/main.c -o bmp_to_ascii.exe
.\bmp_to_ascii.exe
~~~

On macOS or Linux with Make and a C compiler, run the following command.

~~~sh
make run
~~~

The [sample](input.bmp) is 64 pixels wide and 32 pixels high. The converter writes 128 characters per row. If the picture wraps, widen your terminal or open `output.txt` in a monospace editor with word wrap off. Each run replaces that output file.

## Decoding a byte

A pixel uses one bit, so each byte encodes eight pixels. In the sample, the byte at offset 122 is `0x60`, or `01100000`. The two adjacent ones form the dot above the letter **i**.

~~~c
int byteIdx = x / 8;
int bit = 7 - (x % 8);
int pix = (row[byteIdx] >> bit) & 1;
~~~

The program reads the most significant bit first. A one produces `##` and a zero produces two spaces. The code maps bit values directly, so reversing the BMP palette reverses which color appears as ink.

## File layout

| Field | Sample value |
| --- | ---: |
| Pixel array offset | 62 bytes |
| Row size, including padding | 8 bytes |
| Pixel data | 256 bytes |
| File size | 318 bytes |

The converter reads dimensions and offsets from the header in little-endian order. It rounds each stored row up to a multiple of four bytes and handles top-down and bottom-up row order. For this image the height field is −32, so the top row comes first.

To use another image, put an uncompressed 1-bit BMP named `input.bmp` in the working directory. Use a Windows DIB header of at least 40 bytes. The 4,096-byte row buffer supports widths up to 32,768 pixels.

## Verification

After building, run `make test` or `py -m unittest discover -s tests -v` on Windows. Only the tests require Python 3.8 or later. The five tests check all 2,048 sample pixels, the saved output, bottom-up rows with padding, incomplete files and invalid header fields. Each test runs in a temporary directory.

## Background

Sheharyar Qureshi, Stony Brook University, ESE 124, Fall 2025. This portfolio version keeps the original bit extraction and rendering logic and adds explicit header decoding, checks for incomplete input and automated tests.
