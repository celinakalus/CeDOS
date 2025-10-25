# CeDOS

Simple x86 operating system written in assembly and C.

## Software Requirements

* CMake + Ninja
* [GCC Cross Compiler + matching binutils](https://wiki.osdev.org/GCC_Cross-Compiler), tailored for freestanding i686-elf-targets
* Doxygen: If you want to build the documentation
* QEMU: To emulate an x86 system. More specifically, `qemu-system-i386`, available via apt.

Easiest way to get these is to use the nix development shell:

```shell
nix develop
```

You may even use `nix build` for building and `nix run` for running with QEMU,
if you like; However, since Nix builds are inherently made to be reproducible,
the resulting image file will not be writeable and QEMU will run in snapshot
mode, discarding all changes to the image during execution (if there are any).

## Development

CeDOS is built using CMake and Ninja:

```shell
cmake -GNinja -Bbuild/ .
ninja -C build/
```

The image is put into `build/images/cedos.img` and can be flashed onto a
bootable storage device or run in QEMU.

For QEMU, there is a convenience script `run.sh` that pre-sets all necessary
QEMU arguments for CeDOS and allows for some basic options (See `run.sh -h`).
The script is copied into the build tree and a `run` target is added, allowing
you to run QEMU easily:

```shell
./build/run.sh

# or, equivalently
ninja -C build/ run
```

`run.sh` optionally lets you specify which image to boot:

```shell
./build/run.sh path/to/cedos.img
```

You can clean a build tree using the `clean` target:

```shell
ninja -C build/ clean
```

## Test Suite

For the test suite, the image is configured differently from the default image,
so a test script `test.sh` is supplied for convenience.

```shell
cd build/
../test.sh
```

