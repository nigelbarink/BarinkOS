#include "superVisorTerminal.h"
#include "../storage/ata pio/ATAPIO.h"
#include "../storage/partitiontables/mbr/MasterBootRecord.h"
#include "../storage/filesystems/FAT/FAT.h"
#include "../drivers/vga/vesa.h"
#include "../memory/VirtualMemoryManager.h"
#include "../prekernel/bootstructure.h"

extern BootInfoBlock* BIB;
extern uint32_t g_mbi_phys;

bool isRunning = true;
extern "C" void startSuperVisorTerminal()
{


    /*
    * Show a little banner for cuteness
    */
    printf("|===    BarinkOS       ===|\n");

    while (isRunning){
           
           printf("SUPERVISOR:>$ " );
            int characterCount = 0;
            char command[10] = "";
         
            // NOTE: lets just show a kernel prompt                
            uint8_t ScanCode = getKey();
            while( ScanCode  != 0x1C )
            {
                char character = getASCIIKey();
                kterm_put(character );
                // wHAT THE HELL

                if( characterCount  < 10 ){
                    command[characterCount] = character;  
                    characterCount++;
                }

                ScanCode = getKey(); 
            }
            printf("\n");
            KeyHandled();
            

            if ( strncmp("DATE", command , characterCount ) == 0 )
            {
                 read_rtc();
                 printf("======= Time & Date ==========\n");
                 printf("   - Date:     %02d-%02d-%02d\n",day, month, year);
                 printf("   - Time:     %02d:%02d:%02d\n" , hour, minute, second);
                 printf("   - Ticks:    %09d\n", pit_tick);            
            }
            if( strncmp ("MEMORY" , command , characterCount) == 0 )
            {
                // Show memory layout
                printf("========= Memory (very inaccurate) ==========\n");
                printf("Kernel MemoryMap:\n");
                printf("kernel: 0x%x - 0x%x\n", &kernel_begin , &kernel_end);         
                printf("Frames used: %d blocks of 4 KiB\n", GetUsedBlocks());  

            }
            if(strncmp("TEST", command, characterCount) == 0)
            {
                // TEST #DE exception
               asm volatile ("MOV $4, %AX ;  MOV $0, %BX ; DIV %BX"); // IRS 0
            }
            if (strncmp("VERSION", command , characterCount) == 0)
            {
                // Show version information 
                printf("========= Version ========\n");

                asm volatile ("movl $0x666, %eax; int $0x50");

            }
            if(strncmp("CLEAR", command, characterCount) == 0)
            {
                kterm_init();
                printf("|===    BarinkOS       ===|\n");
            }
            if(strncmp("LIST", command, 4) == 0)
            {

                // slice off the command part
                char args[characterCount - 4];
                for(int i = 5 ; i < characterCount; i++) {
                    args[i] = command[i];
                }

                printf("=============== DIRECTORY LISTING =================\n");
                printf("Path to show %s\n", args);
            }

            if(strncmp("DEVICES", command, characterCount) == 0){
                printf("================ CONNECTED DEVICES ===============\n");

            }
            if(strncmp("VGA", command, characterCount) == 0){
                printf("================ VGA DEMO ===============\n");
                multiboot_info_t* mbi = (multiboot_info_t*)((uint32_t)PADDR_TO_VADDR(g_mbi_phys));
                initVBEDevice(mbi);
                if (VbeModeInfo == nullptr || VbeModeInfo->framebuffer == 0){
                    printf("No VBE framebuffer available!\n");
                } else {
                    // map the framebuffer into virtual memory
                    uint32_t fb = VbeModeInfo->framebuffer;
                    uint32_t fb_pages = (VbeModeInfo->pitch * VbeModeInfo->height + 4095) / 4096;
                    for (uint32_t p = 0; p < fb_pages; p++)
                        Immediate_Map((uint32_t)PADDR_TO_VADDR(fb + p * 4096), fb + p * 4096);
                    printf("Framebuffer at 0x%x (%dx%dx%d)\n", fb,
                           VbeModeInfo->width, VbeModeInfo->height, VbeModeInfo->bpp);
                    // draw a colourful demo: border, diagonal lines, rectangles
                    int w = VbeModeInfo->width, h = VbeModeInfo->height;
                    drawRect(0, 0, w, h, 0x00203040);
                    drawRect(10, 10, w - 20, h - 20, 0x00000000);
                    for (int x = 0; x < w; x += 16)
                        drawLine(0, 0, x, h - 1, 0x00FF0000 + (x % 0xFF));
                    for (int y = 0; y < h; y += 16)
                        drawLine(0, 0, w - 1, y, 0x0000FF00 + (y % 0xFF));
                    drawRect(w/2 - 100, h/2 - 50, 200, 100, 0x00FFFF00);
                    printf("Done! Look at the VGA display.\n");
                }
            }


            printf("executed command: %s\n", command);


            delay(1000);
        }   
}