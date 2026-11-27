# Universal SUBLEQ+ Virtual Machine

A zero-dependency, single-file C/Objective-C virtual machine capable of booting the **Eternal Software Initiative (ESI) Linux 6.19.0** kernel on both **macOS** (via native Cocoa/CoreGraphics) and **Linux** (via native X11), featuring full USB HID keyboard input and an `800×512` `tty0` graphical framebuffer.

## Features
- **One-Instruction Architecture (OISC):** Implements `SUBLEQ+` (subtract and branch if less than or equal to zero) with indirect addressing, real-time clock traps, and preemptive timer interrupts.
- **Zero External Dependencies:** Compiles natively using built-in macOS `Cocoa` frameworks or standard Linux `X11`—no SDL or third-party libraries required.
- **Graphical `tty0` & Keyboard Support:** Renders the `800×512` RGBA framebuffer (`0x5fe70000`) at 60 FPS and translates key presses/releases into USB HID scancodes for the Linux console and graphical apps (`fbclock`, `doom`, etc.).

## Build & Run

1. **Compile using `make`** (automatically detects macOS vs. Linux):
   ```bash
   make
   ```

2. **Download and decompress the ESI Linux boot image:**
   ```bash
   curl -fLO https://github.com/adriancable/eternal/raw/refs/heads/main/capsules/vmlinux.bootimage.xz
   xz -d vmlinux.bootimage.xz
   ```

3. **Boot Linux:**
   ```bash
   ./subleq_vm vmlinux.bootimage
   ```

## Manual Compilation (Without `make`)

- **macOS:**
  ```bash
  cc -O3 -march=native -x objective-c subleq_vm.c -framework Cocoa -o subleq_vm
  ```
- **Linux:**
  ```bash
  cc -O3 -march=native subleq_vm.c -lX11 -lpthread -o subleq_vm
  ```
EOF
