//
// Created by nigel on 10/28/23.
//
#include "klog.h"
#include "terminal/kterm.h"
#include <CoreLib/Memory.h>

const char* ForeGroundColourReset = "\e[39m";

// Minimal varargs formatter (supports %s %d %u %x %c) into a buffer
static int klog_vformat(char* out, const char* fmt, unsigned char** arg){
    int n = 0;
    while (*fmt){
        if (*fmt != '%'){ out[n++] = *fmt++; continue; }
        fmt++;
        switch (*fmt++){
            case 's': {
                const char* s = (const char*)*arg++;
                if (!s) s = "(null)";
                while (*s) out[n++] = *s++;
                break;
            }
            case 'd': {
                int v = *(int*)arg++;
                char tmp[12]; int t = 0;
                if (v < 0){ out[n++] = '-'; v = -v; }
                do { tmp[t++] = '0' + (v % 10); v /= 10; } while (v);
                while (t) out[n++] = tmp[--t];
                break;
            }
            case 'u': {
                unsigned v = *(unsigned*)arg++;
                char tmp[12]; int t = 0;
                do { tmp[t++] = '0' + (v % 10); v /= 10; } while (v);
                while (t) out[n++] = tmp[--t];
                break;
            }
            case 'x': {
                unsigned v = *(unsigned*)arg++;
                char tmp[12]; int t = 0;
                do { int r = v & 0xF; tmp[t++] = r < 10 ? '0'+r : 'a'+r-10; v >>= 4; } while (v);
                while (t) out[n++] = tmp[--t];
                break;
            }
            case 'c': out[n++] = (char)*(int*)arg++; break;
            case '%': out[n++] = '%'; break;
            default: out[n++] = '?'; break;
        }
    }
    out[n] = 0;
    return n;
}

static void klog_emit(const char* colour, const char* message, unsigned char** arg){
    // VGA
    printf(message, arg);

    // Serial (formatted)
    char buf[512];
    int len = klog_vformat(buf, message, arg);

    Serial com1 = Serial({ COM1, 0x03, 0x00 });
    com1.write((void*)colour, strlen(colour));
    com1.write((void*)buf, len);
    com1.write((void*)ForeGroundColourReset, strlen(ForeGroundColourReset));
}

void print_dbg(const char* message, ...){
    auto **arg = (unsigned char**)&message;
    arg++;
    klog_emit("\e[32m", message, arg);
}

void print_info(const char* message, ...){
    auto **arg = (unsigned char**)&message;
    arg++;
    klog_emit("\e[34m", message, arg);
}

void print_err(const char* message, ...){
    auto **arg = (unsigned char**)&message;
    arg++;
    klog_emit("\e[31m", message, arg);
}
