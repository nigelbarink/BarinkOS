# BarinkOS Kernel Architecture

This document describes how each part of the kernel works. Source lives under `kernel/`.

## Boot flow

1. **GRUB** loads `/boot/myos.bin` (multiboot v1) from the FAT16 partition on `disk.img`
   and jumps to `_start` in `kernel/boot/boot.s` with the multiboot info pointer in `ebx`.
2. **boot.s** sets up the boot page directory/table:
   - identity-maps the first 4 MiB (temporarily, for the transition),
   - maps the same 4 MiB at the higher half `0xC0000000`,
   - maps VGA text memory at `0xC03FF000`,
   - sets **PDE 1023 = page directory itself** (recursive mapping),
   - enables paging, jumps to the higher half, then **clears PDE 0** (identity map removed).
3. **prekernelSetup** (`kernel/prekernel/prekernel.cpp`) converts `mbi` to virtual,
   walks the multiboot memory map (advancing by bytes), sums available RAM,
   initialises the PMM, marks kernel/low-1MiB/bitmap regions used, frees available
   regions, and fills the `BootInfoBlock` (BIB).
4. **kernel()** (`kernel/kernel.cpp`) runs `kterm`, GDT, IDT, heap, then the
   supervisor terminal.

## Memory management

- **PMM** (`memory/PhysicalMemoryManager.*`): bitmap at physical `0x200000`
  (accessed via higher-half virtual). 1 bit = 1 page (4 KiB), bit index = `addr >> 12`.
  `allocate_block()` returns a **higher-half virtual** address; `free_block()` accepts
  physical or virtual. Region functions are bounds-checked against `max_blocks`.
- **VMM** (`memory/VirtualMemoryManager.cpp`): uses **recursive page directory mapping** —
  the page directory is at `0xFFFFF000`, page table *i* at `0xFFC00000 + (i << 12)`.
  `AllocatePage`/`FreePage`/`Immediate_Map` all go through the recursive window;
  PTE index is masked with `0x3FF` (10 bits). New PDEs invalidate the recursive
  entry with `invlpg`.
- **Heap** (`memory/KernelHeap.cpp`): 4 KiB heap at the first free block
  (higher-half virtual), block-header allocator (`malloc`/`free`).

## Interrupts

- IDT in `interrupts/idt.cpp`. The **#PF handler dumps CR2, CR3, EIP and the decoded
  error code to both VGA and serial** (via klog), then halts.
- PIC/IRQ tables in `irq_table.s`/`irs_table.s`, PIT timer in `drivers/pit`,
  PS/2 keyboard in `drivers/ps-2`.

## Logging

- **klog** (`klog.h/cpp`): `print_dbg` (green), `print_info` (blue), `print_err` (red) —
  each writes to VGA (`printf`) and to serial COM1 with ANSI colours. Varargs are
  formatted on both channels.

## Storage / VFS

- **ATA PIO** (`storage/ata pio/ATAPIO.cpp`): LBA28 reads/writes on the primary master.
- **MBR** (`storage/partitiontables/mbr/`): partition table parsing.
- **FAT16** (`storage/filesystems/FAT/`): mount, root-dir lookup, cluster-chain reads.
  All sector reads add the partition start LBA (from the MBR). MBR and BPB are cached
  in static buffers (the heap is tiny).
- **VFS** (`storage/vfs/`): `resolve()` walks path components through dentry lists with
  8.3-aware name matching; `open/read/write/close` dispatch through inode/file ops and
  track `f_pos`. `LIST` and `CAT` shell commands use them.

## Graphics

- **VESA/BGA** (`drivers/vga/vesa.cpp`): `setVBEMode(w,h,bpp)` programs the Bochs/QEMU
  BGA registers (ports 0x1CE/0x1CF — note this repo's `outw(value, port)` arg order).
  Framebuffer is QEMU std-VGA PCI BAR0 at physical `0xFD000000`, identity-mapped by the
  kernel. `putPixel`/`drawLine`/`drawRect` draw into it. The `VGA` supervisor command
  runs a demo. GUI primitives (cursor/window) live in `kernel/gui/` (migrated, not wired).

## Serial

- `drivers/serial/serial.cpp`: `Serial` class, read/write on COM ports. Used by klog.

## Supervisor terminal

- `supervisorterminal/superVisorTerminal.cpp`: command loop. Commands: `DATE`, `MEMORY`,
  `TEST` (#DE), `VERSION`, `CLEAR`, `LIST [path]`, `CAT <path>`, `DEVICES`, `VGA`.

## Build & run

- `./run.sh` builds CoreLib + kernel, copies the kernel onto `disk.img` with mtools
  (no root needed), and boots QEMU from the disk via GRUB.
