#include "superVisorTerminal.h"
#include "../storage/ata pio/ATAPIO.h"
#include "../storage/partitiontables/mbr/MasterBootRecord.h"
#include "../storage/filesystems/FAT/FAT.h"
#include "../drivers/vga/vesa.h"
#include "../memory/VirtualMemoryManager.h"
#include "../prekernel/bootstructure.h"
#include "../storage/vfs/vfs.h"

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
                // LIST or LIST <path> — resolve and print children
                char path[64] = "/";
                if (characterCount > 5){
                    int j = 0;
                    for (int i = 5; i < characterCount && j < 63; i++)
                        path[j++] = command[i];
                    path[j] = 0;
                }
                printf("=============== DIRECTORY LISTING: %s ===============\n", path);
                DirectoryNode* dir = VirtualFileSystem::resolve(path);
                if (dir == nullptr){
                    printf("path not found: %s\n", path);
                } else {
                    if (dir->children == nullptr && dir->node != nullptr && dir->node->lookup != nullptr)
                        dir->node->lookup(dir->node, dir);
                    int count = 0;
                    for (List* c = dir->children; c != nullptr; c = c->next){
                        auto* e = (DirectoryNode*)c->data;
                        printf("  ");
                        for (int k = 0; k < 11; k++) kterm_put(e->name[k]);
                        printf("  %d bytes\n", e->node ? e->node->size : 0);
                        count++;
                    }
                    printf("(%d entries)\n", count);
                }
            }
            if(strncmp("CAT", command, 3) == 0)
            {
                // CAT <path> — open, read, print
                char path[64] = "";
                if (characterCount > 4){
                    int j = 0;
                    for (int i = 4; i < characterCount && j < 63; i++)
                        path[j++] = command[i];
                    path[j] = 0;
                }
                // strip leading space
                char* p = path;
                while (*p == ' ') p++;
                FILE* f = VirtualFileSystem::open(p, 0);
                if (f == nullptr){
                    printf("cannot open %s\n", p);
                } else {
                    static char buf[4096];
                    int n = VirtualFileSystem::read(f, buf, sizeof(buf) - 1);
                    buf[n > 0 ? n : 0] = 0;
                    printf("%s\n", buf);
                    VirtualFileSystem::close(f);
                }
            }

            if(strncmp("DEVICES", command, characterCount) == 0){
                printf("================ CONNECTED DEVICES ===============\n");

            }
            if(strncmp("VGA", command, characterCount) == 0){
                printf("================ VGA DEMO ===============\n");
                if (!setVBEMode(1024, 768, 32)){
                    printf("Failed to set VBE mode!\n");
                } else {
                    uint32_t fb = g_fb_addr;
                    uint32_t fb_pages = (g_fb_pitch * g_fb_height + 4095) / 4096;
                    for (uint32_t p = 0; p < fb_pages; p++)
                        Immediate_Map(fb + p * 4096, fb + p * 4096); // identity-map framebuffer
                    printf("Framebuffer at 0x%x (%dx%dx%d)\n", fb,
                           g_fb_width, g_fb_height, g_fb_bpp);
                    // draw a colourful demo: border, diagonal lines, rectangles
                    int w = g_fb_width, h = g_fb_height;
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