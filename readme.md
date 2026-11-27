# Universal SUBLEQ+ Virtual Machine

A zero-dependency single-file C/Objective-C virtual machine capable of booting the **Eternal Software Initiative (ESI) Linux 6.19.0** kernel on both **macOS** (via native Cocoa/CoreGraphics) and **Linux** (via native X11), featuring full USB HID keyboard input and an `800×512` `tty0` graphical framebuffer.

## Features
- **Single-Instruction Architecture (OISC):** Implements `SUBLEQ+` (subtract and branch if less than or equal to zero) with indirect addressing, real-time clock traps, and preemptive timer interrupts.
- **Zero External Dependencies:** Uses built-in macOS frameworks (`Cocoa`) or standard Linux `X11`—no SDL or third-party packages required.
- **Full Keyboard & Framebuffer Support:** Renders the `800×512` RGBA framebuffer (`0x5fe70000`) at 60 FPS and translates native key presses/releases into USB HID scancodes for the Linux console and graphical apps (such as `fbclock` and `doom`).

## Build & Run

### macOS
```bash
cc -O3 -march=native -x objective-c subleq_vm.c -framework Cocoa -o subleq_vm
./subleq_vm vmlinux.bootimage
```

### Linux
```bash
cc -O3 -march=native subleq_vm.c -lX11 -lpthread -o subleq_vm
./subleq_vm vmlinux.bootimage
```

## Getting the Linux Boot Image
Download `vmlinux.bootimage.xz` from the [Eternal Software Initiative](https://github.com) repository and decompress it before running:

```bash
curl -fLO https://githubusercontent.com
xz -d vmlinux.bootimage.xz
./subleq_vm vmlinux.bootimage
```
