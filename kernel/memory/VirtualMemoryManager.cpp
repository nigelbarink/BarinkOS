#include "VirtualMemoryManager.h"
#include "PhysicalMemoryManager.h"
#include "../../CoreLib/Memory.h"

#define ALIGN(addr, align) (((addr) & ~((align) - 1 )) + (align))

extern uint32_t boot_page_directory[1024] ; // points to the wrong location

extern uint32_t boot_page_table[1024];


void flush_cr3(){
    asm volatile("movl %cr3, %ecx;"
	             "movl %ecx, %cr3");
}


void AllocatePage(uint32_t vaddr)
{
    //uint32_t page_aligned_address = ALIGN(vaddr, 4096);

    // allocate a page at  virtual address
    int PageDirectoryEntryIndex = vaddr >> 22;
    int PageTableEntryIndex = (vaddr >> 12) & 0x1FFF;

    printf("Allocation happening at PDE: %d PTE: %d\n", PageDirectoryEntryIndex, PageTableEntryIndex);

    uint32_t* page_table;
    // check if the page directory entry is marked as present
    if (boot_page_directory[PageDirectoryEntryIndex] & 0x1 )
    {
        printf("Directory entry is marked as present\n");
        page_table = (uint32_t*)((boot_page_directory[PageDirectoryEntryIndex] & 0xFFFFE000) + 0xC0000000);

    } else {
        printf("Mapping a new page directory entry with a page table\n");
        // allocate a physical block for the new page table, zero it, and set the PDE
        void* new_page_table = allocate_block();
        memset(new_page_table, 0, 1024 * sizeof(uint32_t));
        boot_page_directory[PageDirectoryEntryIndex] = VADDR_TO_PADDR(new_page_table) | 0x3;
        page_table = (uint32_t*)((boot_page_directory[PageDirectoryEntryIndex] & 0xFFFFE000) + 0xC0000000);
    }

    printf("Page table address: 0x%x\n", (uint32_t)page_table);
    // check if the page table entry is marked as present
    if ( page_table[PageTableEntryIndex] & 0x1 )
    {
        printf("page already present!\n");
    } else{
        printf("Mapping a physical page.\n");
        // Map the entry to a physical page
        page_table[PageTableEntryIndex] = VADDR_TO_PADDR(allocate_block()) | 0x3;
    }

    asm ("cli; invlpg (%0); sti" :: "r" (vaddr) : "memory" );


}

void FreePage(uint32_t vaddr )
{
    // uint32_t page_aligned_address = ALIGN(vaddr, 4096);

    // allocate a page at  virtual address
    int PageDirectoryEntryIndex = vaddr >> 22;
    int PageTableEntryIndex = (vaddr >> 12) & 0x1FFF;

    uint32_t* pageTable = (uint32_t*)((boot_page_directory[PageDirectoryEntryIndex] & 0xFFFFE000) + 0xC0000000);


    void* physicalAddressToFree = (void*)(pageTable[PageTableEntryIndex] & 0xFFFFE000);
    free_block(physicalAddressToFree);

    pageTable[PageTableEntryIndex] = 0x0;


}


void Immediate_Map (  uint32_t vaddr, uint32_t paddr)
{
    printf("map 0x%x to 0x%x\n", paddr, vaddr);
    // allocate a page at  virtual address
    int PageDirectoryEntryIndex = vaddr >> 22;
    int PageTableEntryIndex = (vaddr >> 12) & 0x1FFF;

    printf("Map address at PDE 0x%x PTE  0x%x\n", PageDirectoryEntryIndex, PageTableEntryIndex);
    printf("boot pagedirectoy address: 0x%x\n", &boot_page_directory);
    printf("PDE : 0x%x\n", boot_page_directory[PageTableEntryIndex]);
     if (boot_page_directory[PageDirectoryEntryIndex] & 0x1 ) {
        printf("Directory entry is marked as present\n");

    } else {
        printf("Mapping a new page directory entry with a page table\n");
        // mark the page table as present and allocate a physical block for it

        void* new_page_dir = allocate_block();
        memset(new_page_dir, 0 , 1024 * sizeof (uint32_t));
        printf("New page directory address 0x%x\n", &new_page_dir);
        boot_page_directory[PageDirectoryEntryIndex] = VADDR_TO_PADDR(new_page_dir) | 0x3;
    }

    printf("PDE found at : 0x%x\n", (uint32_t) &boot_page_directory[PageDirectoryEntryIndex]);
    uint32_t* page_table = (uint32_t*)((boot_page_directory[PageDirectoryEntryIndex] & 0xFFFFE000) + 0xC0000000);
    printf("Page table address: 0x%x\n", (uint32_t)page_table);

      // check if the page table entry is marked as present
    if ( page_table[PageTableEntryIndex] & 0x1 )
    {
        printf("page already present!\n");
        printf("Entry found at addr: 0x%x\n", &(page_table[PageTableEntryIndex]));
    } else{
        printf("Mapping a physical page.\n");
        // Map the entry to a physical page
        page_table[PageTableEntryIndex] = (uint32_t)(paddr | 0x3);
    }


    asm ("invlpg (%0)" :: "r" (vaddr) : "memory" );
}


// NOT IMPLEMENTED
void Immediate_Unmap(uint32_t vaddr)
{
    // NOTE: I will implement lazy unmapping for now 
    //uint32_t page_aligned_address = ALIGN(vaddr, 4096);

    // allocate a page at  virtual address
    //int PageDirectoryEntryIndex = vaddr >> 22;
    //int PageTableEntryIndex = (vaddr >> 12) & 0x1FFF;

}
