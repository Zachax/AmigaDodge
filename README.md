# Amiga first graphics exercise

A simple dodge game for the Commodore Amiga 500,
written in C as a retro programming exercise.

## Target platform

- Amiga 500
- Kickstart 1.3
- Motorola 68000

## Development environment

- Visual Studio Code
- VSC Amiga extension (Amiga C/C++ Compile, Debug & Profile v1.8.2)
- GCC cross-compiler
- WinUAE

## Controls

- Arrow keys: Move
- Space: Restart
- ESC: Exit

## Technical notes regarding to compiling etc.
Most of the VSC Amiga extension support files are dropped out from this GIT repository, so this is not ready to use out of the package. If you really want to compile this, you should install the referred extension, and run command: "Amiga: Init Project" and replace its main source files. The project init will additionally install a demo project, so there may be several unnecessary files with it.