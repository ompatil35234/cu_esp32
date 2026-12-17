# Control Unit ESP32

Control Unit for a distributed emulator of RUCA-8, an 8-bit breadboard computer.

## Overview

This project is paired with [reg_mem_pico2](https://github.com/ompatil35234/reg_mem_pico2),
a register file and memory (with MMIO) for RUCA-8 made on a Raspberry Pi Pico 2.

## Contents

- `programs/`: Contains some test programs for this project.
- `src/`: Contains the source code of the project.
- `CMakeLists.txt`: A `CMakeLists.txt` that links and configures the project.
- `shell.nix`: A `shell.nix` which sets up a nix and bash environment to
    conveniently build and flash the project.

## Build/Run

### On NixOS or with Nix

Open a new nix shell with the command
```bash
nix-shell
```
This should set up the project and its dependencies. Run
```bash
build
```
to build the project, once, initially, and whenever the file structure changes.

For normal code changes, run with the ESP32 connected via USB.
```bash
flash
```
You may need to add yourself to the `dialout` group. Alternatively, you may use
```bash
sudo -E idf.py flash
```

### On Linux (non-Nix)

Install ESP-IDF's prerequisites based on the
[official ESP-IDF Linux/macOS setup guide](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/get-started/linux-macos-setup.html).

In every new terminal, source the export script to put `idf.py` on your
`PATH`:
```bash
. ~/esp/esp-idf/export.sh
```

Then, from this project's directory:
```bash
idf.py set-target esp32
idf.py build
idf.py flash
```

You may need to add yourself to the `dialout` or `uucp` groups. Alternatively,
you may use
```bash
sudo -E idf.py flash
```

### On Windows

The simplest path is the official
[ESP-IDF Windows Installer](https://dl.espressif.com/dl/esp-idf/), which
installs ESP-IDF and all prerequisites and creates an ESP-IDF Command Prompt
Start Menu shortcut. From that command prompt:
```cmd
cd path\to\cu_esp32
idf.py set-target esp32
idf.py build
idf.py -p COMx flash
```
Replace `COMx` with the serial port the ESP32 enumerated as (visible in
Device Manager -> Ports).

## License

The MIT License (MIT)
Copyright © 2026 Om Patil

