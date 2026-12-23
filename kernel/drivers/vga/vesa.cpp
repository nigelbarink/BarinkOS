#include "vesa.h"
#include "VBE.h"
#include "../../memory/PhysicalMemoryManager.h"
#include "../../io/io.h"
VbeInfoBlock* vbeInfo;
vbe_mode_info_structure* VbeModeInfo;

// Framebuffer info after setVBEMode()
uint32_t g_fb_addr = 0;
uint32_t g_fb_pitch = 0;
uint16_t g_fb_width = 0;
uint16_t g_fb_height = 0;
uint8_t  g_fb_bpp = 0;

// Set a linear graphics mode via the Bochs/QEMU BGA registers
// NOTE: this repo's outw() takes (value, port), unlike standard outw(port, value)
static inline void bga_write(uint16_t index, uint16_t value){
    outw(index, VBE_DISPI_IOPORT_INDEX);
    outw(value, VBE_DISPI_IOPORT_DATA);
}
static inline uint16_t bga_read(uint16_t index){
    outw(index, VBE_DISPI_IOPORT_INDEX);
    return inw(VBE_DISPI_IOPORT_DATA);
}

bool setVBEMode(uint16_t width, uint16_t height, uint8_t bpp){
    bga_write(VBE_DISPI_INDEX_XRES, width);
    bga_write(VBE_DISPI_INDEX_YRES, height);
    bga_write(VBE_DISPI_INDEX_BPP, bpp);
    bga_write(VBE_DISPI_INDEX_ENABLE, 0x01 | 0x40); // enable + linear framebuffer

    // read back
    g_fb_width = bga_read(VBE_DISPI_INDEX_XRES);
    g_fb_height = bga_read(VBE_DISPI_INDEX_YRES);
    g_fb_bpp = bga_read(VBE_DISPI_INDEX_BPP);
    g_fb_pitch = g_fb_width * (g_fb_bpp / 8);
    g_fb_addr = 0xE0000000; // QEMU BGA framebuffer is at this physical address

    print_dbg("BGA readback: %dx%d %dbpp\n", g_fb_width, g_fb_height, g_fb_bpp);
    return g_fb_width == width && g_fb_height == height && g_fb_bpp == bpp;
}

void initVBEDevice(multiboot_info_t* mbt){
    print_dbg("initVBEDevice");

    // vbe info pointers are physical addresses in multiboot v1
    vbeInfo = (VbeInfoBlock*) PADDR_TO_VADDR(mbt->vbe_control_info);
    print_dbg("Signature: %s, V0x%x\n", vbeInfo->VbeSignature, vbeInfo->VbeVersion);

    VbeModeInfo = (vbe_mode_info_structure*) PADDR_TO_VADDR(mbt->vbe_mode_info);

    print_dbg("VESA video mode info: Width: %d Height: %d BPP: %d\n", VbeModeInfo->width, VbeModeInfo->height , VbeModeInfo->bpp);
    print_dbg("VideoMemory Location: 0x%x \n", VbeModeInfo->framebuffer );
}

void putPixel( int x, int y , uint32_t colour){
    if (g_fb_addr == 0) return;
    *(uint32_t*) ( (uint32_t)PADDR_TO_VADDR(g_fb_addr) + g_fb_pitch * y + 4 * x ) = colour;
}
void drawLine(int x1, int y1, int x2, int y2, uint32_t colour ){
    print_dbg("drawline\n");
    // See Bresenham's line algorithm
    int deltaX = x2 - x1;
    int deltaY = y2 - y1;
    int D = 2 * deltaY - deltaX;
    int y = y1;

    for ( int x = x1; x < x2; x++){
      putPixel(x,y, colour);
      if( D > 0){
        y +=1;
        D = D - 2 * deltaX;
      }
      D = D + 2 * deltaY;
    }



}
void drawRect ( int x, int y, int width, int height, uint32_t colour ){
    print_dbg("drawRect\n");
    for ( int i = x; i < x + width; i ++)
    {
      for(int j = y; j < y + height; j++){
        
        putPixel(i,j, colour);
      }
    }

}


void blueDiagnalLineTest(multiboot_info_t* mbt){
    multiboot_uint32_t color;
    unsigned i;
    void *fb = (void *) (unsigned long) mbt->framebuffer_addr;

     switch (mbt->framebuffer_type)
        {
        case MULTIBOOT_FRAMEBUFFER_TYPE_INDEXED:
          {
            unsigned best_distance, distance;
            struct multiboot_color *palette;
            
            palette = (struct multiboot_color *) mbt->framebuffer_palette_addr;

            color = 0;
            best_distance = 4*256*256;
            
            for (i = 0; i < mbt->framebuffer_palette_num_colors; i++)
              {
                distance = (0xff - palette[i].blue) * (0xff - palette[i].blue)
                  + palette[i].red * palette[i].red
                  + palette[i].green * palette[i].green;
                if (distance < best_distance)
                  {
                    color = i;
                    best_distance = distance;
                  }
              }
          }
          break;

        case MULTIBOOT_FRAMEBUFFER_TYPE_RGB:
          color = ((1 << mbt->framebuffer_blue_mask_size) - 1) 
            << mbt->framebuffer_blue_field_position;
          break;

        case MULTIBOOT_FRAMEBUFFER_TYPE_EGA_TEXT:
          color = '\\' | 0x0100;
          break;

        default:
          color = 0xffffffff;
          break;
        }
      for (i = 0; i < mbt->framebuffer_width
             && i < mbt->framebuffer_height; i++)
        {
          switch (mbt->framebuffer_bpp)
            {
            case 8:
              {
                multiboot_uint8_t *pixel = (multiboot_uint8_t*)fb + mbt->framebuffer_pitch * i + i;
                *pixel = color;
              }
              break;
            case 15:
            case 16:
              {
                multiboot_uint16_t *pixel
                  = (multiboot_uint16_t*)fb + mbt->framebuffer_pitch * i + 2 * i;
                *pixel = color;
              }
              break;
            case 24:
              {
                multiboot_uint32_t *pixel
                  = (multiboot_uint32_t*)fb + mbt->framebuffer_pitch * i + 3 * i;
                *pixel = (color & 0xffffff) | (*pixel & 0xff000000);
              }
              break;

            case 32:
              {
                multiboot_uint32_t *pixel
                  = (multiboot_uint32_t*)fb + mbt->framebuffer_pitch * i + 4 * i;
                *pixel = color;
              }
              break;
            }
        }
}

