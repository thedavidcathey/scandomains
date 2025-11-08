# Domain Scanner

A C program that scans all three-letter .com domain names using libresolv and pthreads for parallel processing.

## Build

```bash
make
```

## Usage

```bash
./scandomains [--threads N]
```

- `--threads N`: Number of threads to use (default: 4)

## Example

```bash
./scandomains --threads 8
```

The program will scan all combinations from aaa.com to zzz.com and save found domains to `found_domains.txt`.

## Notes

- The program uses DNS resolution to check domain existence
- Results are printed to stdout and saved to found_domains.txt
- Thread-safe file writing with mutex protection
- Work is distributed evenly across threads
