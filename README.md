# Writing an Operating system
## As a learning experience!
Inspired by people like Linus Torvalds and Andreas Kling

![Logo](images/BarinkOS.png)

________________________
### The goal

Writing a hobby operating system to better understand the basic building
blocks of any operating system. The north star: **run bash**. Every milestone
below is a step on that road.

________________________
### Roadmap

The tracker on Gitea drives development; milestones in order:

- [x] Higher-half kernel with paging (recursive page directory mapping)
- [x] Simple effective memory management (PMM/VMM/heap)
- [ ] Deterministic kernel initialization (fail-fast boot, per-device IRQs)
- [ ] Initrd v1: ustar archive mounted at boot (tmpfs)
- [ ] Ring 3: first user-mode program (syscall ABI)
- [ ] Processes: per-process page directories, ELF loader, scheduler
- [ ] Ethernet: first frames on the wire (RTL8139)

Later, in rough order of dependency: block-device abstraction and ATAPI,
SSE and threads, sync primitives, EXT2, IPC, and one day a window server.

________________________
### What works today

- Higher-half i386 kernel, GRUB/multiboot, prekernel handoff
- Physical + virtual memory management, kernel heap
- IDT with full CPU exception diagnostics (#PF dumps CR2/CR3/EIP)
- klog: leveled logging to VGA and serial
- PCI bus, ATA PIO, MBR partitions, FAT16, VFS with read/write, LIST and CAT
- Supervisor terminal (DATE, MEMORY, VERSION, DEVICES, VGA, ...)
- VESA/BGA framebuffer with GUI primitives (migrated, not wired)
- PS/2 keyboard, PIT, CMOS clock, serial

________________________
### Screenshot(s)

![Scrolling the terminal](screenshots/Screenshot1.png)
The first scrolling boot screen.

![Interrupt handling](screenshots/WIP_interruptHandling.png)
W.I.P - Working on interrupt handling

![Multiboot integration](screenshots/multiboot.png)
Multiboot information can be read by the kernel.

![Page faulting](screenshots/PageFault.png)
Enabled paging and am getting page faults!

![PCI enumeration](screenshots/PCIBusEnumeration.png)
Enumerating the PCI bus

![ATAPI CD-ROM Identification](screenshots/CD-ROM_Identify.png)
Correctly identified our ATAPI device

![Reading Files from FAT-16](screenshots/ReadingFilesFromFAT16.png)
Reading a FILE from a FAT-16 Formatted drive

________________________
### Build & run

`./run.sh` builds CoreLib + kernel, assembles the GRUB disk image, and boots
it in QEMU. Debug over serial (COM1) or with the included .gdbinit.

________________________
### Planning & docs

[See TODO](todo.md)
[See Features](features.md)
[Kernel architecture](docs/KernelArchitecture.md)
[Initrd roadmap](docs/InitrdPlan.md)
[Intro](docs/Intro.md)
[Manuals](docs/Manuals.md)
[Project structure](docs/ProjectStructure.md)

________________________
### Resources

#### General kernel stuff
[wiki.osdev.org/Main_Page](https://wiki.osdev.org/Main_Page)
[Modern Operating Systems [book]](https://www.amazon.com/Modern-Operating-Systems-Tanenbaum-Andrew/dp/1292061421)
[whiteheadsoftware.dev](https://whiteheadsoftware.dev/operating-systems-development-for-dummies/)

#### More specific stuff
[VFS explained: science.unitn.it](https://www.science.unitn.it/~fiorella/guidelinux/tlk/node102.html)