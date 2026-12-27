# FeeFS

**Relocatable byte-array filesystem in C**

FeeFS is a personal filesystem prototype that stores its directory tree, file data and allocation metadata in one caller-owned byte array. Image-relative offsets let an application copy an image to a new memory address and remount it in a compatible host environment. A host test recovered a fragmented 2,200-byte file after relocation.

## Technical reference

[**FeeFS – Filesystem Architecture and Technical Reference Manual (PDF)**](docs/FeeFS-Technical-Reference.pdf) · 28 A4 pages · Revision 1.0

The 15-chapter manual covers the native binary layout, block management, fragmentation, path resolution, buffered I/O and mount validation. It includes measured image layouts, allocation diagrams, host verification and a linked reference for all 27 public functions. [LaTeX source](docs/document.tex) · [Build guide and source evidence](docs/README.md)

## Architecture

![Filesystem layers showing application calls into the relative and core APIs, with directory traversal and allocation operating on a caller-owned writable image.](docs/architecture-overview.png)

| Area | Implementation |
| --- | --- |
| Image | Byte-array-backed storage, variable-sized regions and image-relative metadata offsets |
| Allocation | Best fit for one region, largest-first fragmented allocation and adjacent free-block coalescing |
| Block links | Physical links describe image order. Logical links describe a file or directory's stream order. |
| Namespace and I/O | File and directory management, relative paths and working-directory navigation, plus whole-file heap buffers that write back on flush or close |
| Mount checks | Physical block boundaries, chain coverage, block counts and free-space accounting |

## Build and use

Build the example from the repository root with GCC or Clang in GNU C11 mode. The code uses the C runtime and `strdup`. The output goes to a temporary directory so the tracked executable stays intact.

~~~sh
work=$(mktemp -d)
gcc -std=gnu11 -Wall -Wextra fsm.c rfs.c fs.c -o "$work/feefs-demo"
"$work/feefs-demo"
~~~

The demo formats an in-memory image, creates and navigates directories, then writes and reads a file through the relative API. Application code supplies a writable array of at least 1,024 bytes and keeps the selected array alive. See the [checked public API example](docs/data/example.c) for status handling, buffered writes and relocation.

Rebuild the manual with `make -C docs pdf` using the [TeX prerequisites](docs/README.md#build).

| Location | Contents |
| --- | --- |
| [fs.h](fs.h), [fs.c](fs.c) | Core API, native image format, allocation and directory operations |
| [rfs.h](rfs.h), [rfs.c](rfs.c) | Relative paths, working directory and buffered file handles |
| [fsm.c](fsm.c) | Host demonstration |
| [docs/](docs/) | Technical reference, [source evidence](docs/data/source-evidence.md) and [host verification](docs/verification/README.md) |

## Verification and limitations

The documented host probe allocated a 2,200-byte file across two disjoint regions, copied the entire image to a different memory address, remounted it and recovered all bytes exactly. GCC and Clang built the host demo. The bounded Clang probe completed without AddressSanitizer, UndefinedBehaviorSanitizer or leak diagnostics.

The image uses ABI-dependent packed C structures and native byte order. Flush updates RAM. Embedded operation and physical storage behavior remain unverified. The current implementation has no flash backend, wear leveling or crash-recovery mechanism.

The [limitations chapter](docs/chapters/15-limitations.tex) records two reproduced defects. Deleting a missing item from a valid empty root reports corruption. A failed directory creation can reduce free space without creating a visible entry.

## Authorship and licensing

Andreas Fanninger independently designed the filesystem architecture. The C implementation was developed with AI assistance. The project began as a way to learn Neovim.

The repository has no project-wide license file. The documentation fonts carry their own [SIL Open Font License](docs/framework/fonts/LICENSE.txt).

## Related projects

- [FPGA-RISC](https://github.com/DasMammut/FPGA-RISC) — Custom processor architecture and Verilog RTL implementation.
- [FeeRTOS](https://github.com/DasMammut/FeeRTOS) — Embedded real-time operating system kernel for AVR microcontrollers.
