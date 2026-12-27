# Host verification

Baseline 434446c. The measured ABI is little-endian x86-64 Linux, GCC 13.3.0 and Clang 18.1.3. Assertions are enabled. Run from FeeFS repository root:

~~~sh
probe_dir=$(mktemp -d)
cp fs.c fs.h rfs.c rfs.h fsm.c docs/data/example.c docs/verification/probe.c "$probe_dir/"
cd "$probe_dir"
gcc -std=gnu11 -Wall -Wextra -Wpedantic fsm.c rfs.c fs.c -o demo
./demo
gcc -std=gnu11 -Wall -Wextra -Werror fsm.c rfs.c fs.c -o demo-gcc
clang -std=gnu11 -Wall -Wextra -Werror fsm.c rfs.c fs.c -o demo-clang
./demo-clang
gcc -std=gnu11 -Wall -Wextra -Werror example.c rfs.c fs.c -o example
./example
gcc -std=gnu11 -Wall -Wextra -Wpedantic probe.c rfs.c -o probe
./probe
clang -std=gnu11 -g -O1 -fsanitize=address,undefined \
  -fno-omit-frame-pointer probe.c rfs.c -o probe-san
ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 ./probe-san
~~~

Both compilers built the demo without diagnostics with the flags above. The sample and public example ran successfully. The GCC probe and the Clang sanitizer probe produced the same [probe output](probe-output.txt). The sanitizer run exited 0 with no AddressSanitizer, UndefinedBehaviorSanitizer or leak report. A separate GCC compile of fs.c with -std=c11 -pedantic-errors failed on the missing declaration of strdup in that mode.

The physical scan is independent of mount traversal. Private types are included for ABI inspection and to read metadata laid out by the unmodified implementation. Relocation copies the full image and erases the original bytes before opening the copy. Corruption checks use full-length copies with one header field changed. No target, physical NVM, interrupted write or cross-ABI test was performed.
