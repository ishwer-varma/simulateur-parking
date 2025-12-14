# Linux Build Instructions

This project has been adapted to run on Linux.

## Prerequisites

You need `raylib` installed on your system.
You also need a C compiler (`gcc`) and `make`.

### Installing Raylib

Since `libraylib-dev` is not always available in standard repositories, we provide a script to build and install it from source.

Run the following command:

```bash
./install_raylib.sh
```

This will install the necessary build dependencies and install Raylib to `/usr/local/lib` and `/usr/local/include`.

## Building

Run the following command in the project root:

```bash
make
```

If `pkg-config` is not working or Raylib is installed in a non-standard location, you can specify the path:

```bash
make RAYLIB_PATH=/path/to/raylib
```

## Running

```bash
./parking_sim
```

## Cleaning

```bash
make clean
```
