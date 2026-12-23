#include "./PhysicalMemoryManager.h"
#define IS_ALIGNED(addr, align) !((addr) & ~((align) - 1))
#define ALIGN(addr, align) (((addr) & ~((align) - 1 )) + (align))

uint32_t* memoryBitMap;
uint32_t pmmap_size;
uint32_t max_blocks;
int used_blocks;


void SetupPhysicalMemoryManager(uint32_t mapAddress, uint32_t memorySize ) 
{
     /*
        Every byte contains 8 pages
        A page is 4096 kib 
        Every block (1 bit) represent an page 
    */

    // 1 bit = 1 page (4 KiB). bit index = addr >> 12
    max_blocks = (uint32_t)memorySize / BLOCK_SIZE ;
    printf("Max Blocks: %d\n", max_blocks);

    // Bitmap size in bytes: one bit per block
    uint32_t bitmap_size = (max_blocks + 7) / 8;
    printf("Bitmap size: %d bytes\n",bitmap_size);

    // All blocks start as used; available regions are freed later
    used_blocks = max_blocks;

    // set the address of the memory bitmap (physical -> higher-half virtual)
    memoryBitMap = (uint32_t*) PADDR_TO_VADDR(mapAddress);

    // Set all places in memory as used (0xFF = bit clear = used in this convention)
    memset(memoryBitMap, 0xFF, bitmap_size);

    // Mark the bitmap's own storage as used so it is never handed out (closes #8)
    int bitmap_start_block = mapAddress >> 12;
    int bitmap_blocks = (bitmap_size + BLOCK_SIZE - 1) >> 12;
    for (int i = 0; i < bitmap_blocks; i++)
        bitmap_unset(memoryBitMap, bitmap_start_block + i);
}

// NOTE: This can only give blocks of 4kb at a time!
//         We might at some point want to allocate multiple blocks at once.
void* allocate_block() {
    // Free-block count as uint32_t; == 0 means exhausted (closes #9)
    uint32_t blocks_available = max_blocks - used_blocks;
    if( blocks_available == 0)
    {
        printf("No blocks available. Blocks Delta: 0x%x\n", blocks_available);
        return 0;
    }

    // Find 1 free block somewhere (map_size is in uint32_t words)
    int free_block_index = bitmap_first_unset(memoryBitMap, (max_blocks + 31) / 32);

    if(free_block_index == -1)
    {
        printf("Could not find a good block!\n");
        // Could not find a block
        return (void*)0xFFFF;
    }

    if(free_block_index == 0)
        printf("Somethings wrong!!!\n");

    // Set the block to be used!
    bitmap_unset(memoryBitMap, free_block_index);
    // Increase the used_block count!
    used_blocks++;
    printf("used blocks: 0x%x\n", used_blocks);
    // Return the higher-half virtual address of the physical block
    return PADDR_TO_VADDR(BLOCK_SIZE * free_block_index);
}

void free_block(void* p) {
    // If it is a null pointer we don't need to do anything.
    if(p==0) {
        return;
    }
    // Accept either physical or higher-half virtual pointers
    uint32_t addr = (uint32_t) p;
    if (addr >= PMM_KERNEL_OFFSET) addr = VADDR_TO_PADDR(addr);
    // calculate the index into the bitmap
    int index  = addr / BLOCK_SIZE;
    
    // set the block to be free
    bitmap_set(memoryBitMap, index);
    used_blocks--;
    printf("used blocks: 0x%x, after free\n", used_blocks);

}

void allocate_region(uint32_t startAddress, uint32_t size) {
    // 1 bit = 1 page (4 KiB): bit index = addr >> 12
    int startBlock = startAddress >> 12;
    int NumberOfBlocksToAllocate = (size + BLOCK_SIZE - 1) >> 12;

    for( int i = 0; i < NumberOfBlocksToAllocate; i++)
    {
        int idx = startBlock + i;
        if (idx < 0 || (uint32_t)idx >= max_blocks) continue; // outside managed RAM
        bitmap_unset(memoryBitMap, idx);
        used_blocks++;
    }
}

void deallocate_region(uint32_t  StartAddress , uint32_t size ) {
    // reverse of allocate_region; 1 bit = 1 page (4 KiB)
    int startBlock = StartAddress >> 12;
    int NumberOfBlocks = (size + BLOCK_SIZE - 1) >> 12;

    for(int i = 0; i < NumberOfBlocks; i++)
    {
        int idx = startBlock + i;
        if (idx < 0 || (uint32_t)idx >= max_blocks) continue; // outside managed RAM
        bitmap_set(memoryBitMap, idx);
        used_blocks --;
    }
}

int GetUsedBlocks (){
    return used_blocks;
}
