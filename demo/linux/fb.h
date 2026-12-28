// LovyanGFX's desktop drawing code expects a Linux screen. The demo only draws in memory, so these names just have to exist.
#pragma once
#include <stdint.h>
struct fb_bitfield { uint32_t offset, length, msb_right; };
struct fb_var_screeninfo { uint32_t xres, yres, xres_virtual, yres_virtual, xoffset, yoffset, bits_per_pixel; fb_bitfield red, green, blue, transp; };
struct fb_fix_screeninfo { char id[16]; uint32_t smem_len, line_length; };
#define FBIOGET_VSCREENINFO 0x4600
#define FBIOGET_FSCREENINFO 0x4602
