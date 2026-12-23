# Roadmap: towards an initrd-style system

Goal: boot the kernel from GRUB, then load an **initial ramdisk (initrd)** containing
drivers/tools as a module archive, mount it as a tmpfs, and run a userspace `init`.

## Phase 1 — multiboot modules (initrd v0)
- [ ] Request modules in the multiboot header (flag bit 3) and have GRUB load a
      `barinkrd.img` (tar or custom archive) via `module /boot/barinkrd.img` in grub.cfg.
- [ ] Parse `mbi->mods_addr`/`mods_count` in prekernel; store module ranges in the BIB.
- [ ] Map the module memory (higher half) and validate the archive magic.

## Phase 2 — tmpfs
- [ ] New filesystem type `tmpfs` registered in the VFS with a block-device-independent
      backend (memory). Supports create/read/write/mkdir on in-memory inodes.
- [ ] `mount("tmpfs", "/", ...)` at boot, or mount initrd at `/boot/initrd`.

## Phase 3 — module loading
- [ ] Archive reader: list/extract entries from the initrd into tmpfs.
- [ ] ELF32 module loader: relocate + register module entry points (driver table).
- [ ] Driver framework: `register_driver()`; rtl8139/ATA/ATAPI become loadable modules.

## Phase 4 — userspace init
- [ ] ELF loader for user processes (ring 3, TSS already exists), syscall interface
      (`int 0x50` stub exists).
- [ ] `init` process reads `/etc/inittab`-style config from the initrd, spawns services.
- [ ] Shell as a userspace process reading the keyboard via syscalls.

## Phase 5 — real root fs switch
- [ ] Mount the FAT16 disk at `/` (already works) *under* the tmpfs root via mountpoints,
      then `switch_root`.

## Prerequisites to fix first
- [ ] Block-device abstraction layer so filesystems don't call ATAPIO directly.
- [ ] Dentry cache (currently every lookup re-reads sectors).
- [ ] Heap growth (4 KiB is nearly exhausted by VFS metadata).
- [ ] VFS write support (FAT::Write is a stub).
