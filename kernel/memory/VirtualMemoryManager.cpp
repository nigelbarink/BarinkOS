#include "VirtualMemoryManager.h"
#include "PhysicalMemoryManager.h"
#include "../klog.h"
#include "../../CoreLib/Memory.h"

#define ALIGN(addr, align) (((addr) & ~((align) - 1 )) + (align))

// Recursive page directory mapping (PDE 1023 -> page directory itself):
//   page directory at 0xFFFFF000, page table i at 0xFFC00000 + (i << 12)
#define PAGE_DIR_VADDR   ((uint32_t*)0xFFFFF000)
#define PAGE_TABLE_VADDR(pde) ((uint32_t*)(0xFFC00000 + ((pde) << 12)))

extern uint32_t boot_page_directory[1024];
extern uint32_t boot_page_table[1024];


void flush_cr3(){
    asm volatile("movl %cr3, %ecx;"
	             "movl %ecx, %cr3");
}

// Access the page directory through the recursive mapping
static inline uint32_t* page_directory(){
    return PAGE_DIR_VADDR;
}

// Access the page table for a virtual address through the recursive mapping
static inline uint32_t* page_table_for(uint32_t vaddr){
    return PAGE_TABLE_VADDR(vaddr >> 22);
}


void AllocatePage(uint32_t vaddr)
{
    int pde = vaddr >> 22;
    int pte = (vaddr >> 12) & 0x3FF;

    printf("Allocation happening at PDE: %d PTE: %d\n", pde, pte);

    uint32_t* pd = page_directory();

    if (pd[pde] & 0x1)
    {
        printf("Directory entry is marked as present\n");
    } else {
        printf("Mapping a new page directory entry with a page table\n");
        // allocate a physical block for the new page table, zero it, set the PDE
        void* new_page_table = allocate_block();
        memset(new_page_table, 0, 1024 * sizeof(uint32_t));
        pd[pde] = VADDR_TO_PADDR(new_page_table) | 0x3;
        // invalidate the recursive mapping of the new page table so the PDE takes effect
        asm volatile ("invlpg (%0)" :: "r" ((uint32_t)page_table_for(vaddr)) : "memory");
    }

    uint32_t* pt = page_table_for(vaddr);
    printf("Immediate_Map vaddr=0x%x pde=%d pte=%d pt=0x%x pde_val=0x%x\n", vaddr, pde, pte, (uint32_t)pt, page_directory()[pde]);

    if (pt[pte] & 0x1)
    {
        printf("page already present!\n");
    } else {
        printf("Mapping a physical page.\n");
        pt[pte] = VADDR_TO_PADDR(allocate_block()) | 0x3;
    }

    asm ("cli; invlpg (%0); sti" :: "r" (vaddr) : "memory" );
}

void FreePage(uint32_t vaddr)
{
    int pde = vaddr >> 22;
    int pte = (vaddr >> 12) & 0x3FF;

    uint32_t* pd = page_directory();
    uint32_t* pt = page_table_for(vaddr);

    void* physicalAddressToFree = (void*)(pt[pte] & 0xFFFFE000);
    free_block(physicalAddressToFree);

    pt[pte] = 0x0;
}


void Immediate_Map(uint32_t vaddr, uint32_t paddr)
{
    printf("map 0x%x to 0x%x\n", paddr, vaddr);
    int pde = vaddr >> 22;
    int pte = (vaddr >> 12) & 0x3FF;

    uint32_t* pd = page_directory();

    if (!(pd[pde] & 0x1)) {
        printf("Mapping a new page directory entry with a page table\n");
        void* new_page_table = allocate_block();
        memset(new_page_table, 0, 1024 * sizeof(uint32_t));
        pd[pde] = VADDR_TO_PADDR(new_page_table) | 0x3;
        asm volatile ("invlpg (%0)" :: "r" ((uint32_t)page_table_for(vaddr)) : "memory");
    } else {
        printf("Directory entry is marked as present\n");
    }

    uint32_t* pt = page_table_for(vaddr);
    printf("Immediate_Map vaddr=0x%x pde=%d pte=%d pt=0x%x pde_val=0x%x\n", vaddr, pde, pte, (uint32_t)pt, page_directory()[pde]);

    if (pt[pte] & 0x1)
    {
        printf("page already present!\n");
    } else {
        printf("Mapping a physical page.\n");
        pt[pte] = (uint32_t)(paddr | 0x3);
    }

    asm ("invlpg (%0)" :: "r" (vaddr) : "memory" );
}


// NOT IMPLEMENTED
void Immediate_Unmap(uint32_t vaddr)
{
    // NOTE: I will implement lazy unmapping for now
}
