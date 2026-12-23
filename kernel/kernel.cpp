/*
    Copyright © Nigel Barink 2023
*/
#include "memory/memory.h"
#include "memory/KernelHeap.h"
#include "memory/gdt/gdtc.h"
#include "memory/TaskStateSegment.h"
#include "supervisorterminal/superVisorTerminal.h"
#include "drivers/vga/VBE.h"
#include "pci/pci.h"
#include "drivers/pit/pit.h"
#include "i386/processor.h"
#include "terminal/kterm.h"
#include "interrupts/idt.h"
#include "storage/vfs/vfs.h"
#include "storage/filesystems/FAT/FAT.h"
#include "acpi/acpi.h"
#include "memory/VirtualMemoryManager.h"
#include "drivers/vga/vesa.h"
#include "prekernel/multiboot.h"
#include "prekernel/bootstructure.h"
extern uint32_t g_mbi_phys;
#include "klog.h"


extern BootInfoBlock* BIB;
extern "C"  void LoadGlobalDescriptorTable();
extern "C" void jump_usermode();

void initBootDrive(){
    printf("Boot device: 0x%x\n", BIB->bootDeviceID);
    unsigned int part3 = BIB->bootDeviceID & 0xFF;
    unsigned int part2 = (BIB->bootDeviceID & 0xFF00) >> 8;
    unsigned int part1 = (BIB->bootDeviceID & 0xFF0000) >> 16;
    unsigned int drive = (BIB->bootDeviceID & 0xFF000000) >> 24;
    if (drive == 0x80 )
        printf("booted from disk!\n");
    if(drive == 0x00)
        printf("booted from floppy disk\n");

    printf("Part1: %d, Part2: %d, Part3: %d\n", part1, part2 , part3);
    ATAPIO::Identify(ATAPIO_PORT::Primary, DEVICE_DRIVE::MASTER);
}

extern "C" void kernel ()
{
    kterm_init();
    setup_tss();
    initGDT();
    initidt();
    LoadGlobalDescriptorTable();
    flush_tss();


    print_info("Memory setup complete!\n");
    // Enable interrupts
    asm volatile("STI");



    initHeap();
    //pit_initialise();


    //ACPI::initialize();
    //PCI::Scan();
    processor::initialize();
    processor::enable_protectedMode();
    initBootDrive();
    VirtualFileSystem::initialize();

    print_dbg("Hello debug!\n");
    print_info("Hello info!\n");
    print_err("Hello error!\n");

#define VFS_EXAMPLE
#ifdef VFS_EXAMPLE
    auto fontFile = VirtualFileSystem::open("/FONT    PSF", 0);
    printf("Size of font file: %d bytes\n", fontFile->root->size); // COOL This Works like a charm

#endif

#ifdef VGA_AUTOTEST
    {
        if (setVBEMode(1024, 768, 32)){
            uint32_t fb_pages = (g_fb_pitch * g_fb_height + 4095) / 4096;
            for (uint32_t p = 0; p < fb_pages; p++)
                Immediate_Map((uint32_t)PADDR_TO_VADDR(g_fb_addr + p * 4096), g_fb_addr + p * 4096);
            print_info("FB 0x%x %dx%dx%d\n", g_fb_addr, g_fb_width, g_fb_height, g_fb_bpp);
            int w = g_fb_width, h = g_fb_height;
            drawRect(0, 0, w, h, 0x00203040);
            for (int x = 0; x < w; x += 16) drawLine(0, 0, x, h - 1, 0x00FF0000 + (x % 0xFF));
            for (int y = 0; y < h; y += 16) drawLine(0, 0, w - 1, y, 0x0000FF00 + (y % 0xFF));
            drawRect(w/2 - 100, h/2 - 50, 200, 100, 0x00FFFF00);
            print_info("VGA demo drawn\n");
        } else {
            print_err("setVBEMode failed\n");
        }
    }
#endif

#ifdef USERMODE_RELEASE
    // Lets jump into user mode
    jump_usermode();
#else
    startSuperVisorTerminal();

#endif

}