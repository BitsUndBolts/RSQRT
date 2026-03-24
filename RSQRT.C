#include <stdio.h>
#include <math.h>
#include <time.h>
#include <conio.h>
#include <stdint.h>
#include <i86.h>
#include <stdlib.h>
#include <float.h>
#include <string.h>

typedef uint8_t byte;
byte* vga_mem = (byte*)0xA0000;

float Q_rsqrt(float number) {
    int32_t i;
    float x2, y;
    const float threehalfs = 1.5F;

    x2 = number * 0.5F;
    y  = number;
    i  = * (int32_t *) &y;                      // evil floating point bit level hacking
    i  = 0x5f3759df - ( i >> 1 );               // what the fuck?
    y  = * (float *) &i;
    y = y * (threehalfs - (x2 * y * y));        // 1st iteration
//  y  = y * ( threehalfs - ( x2 * y * y ) );   // 2nd iteration, this can be removed

    return y;
}

float Q_rsqrt_fast(float number) {
    int32_t i;
    float y;

    y  = number;
    i  = * (int32_t *) &y;                      // evil floating point bit level hacking
    i  = 0x5f3759df - ( i >> 1 );               // what the fuck?
    y  = * (float *) &i;

    return y;
}

void set_vga() {
    union REGS r;
    r.w.ax = 0x0013;
    int386(0x10, &r, &r);
}

void set_txt() {
    union REGS r;
    r.w.ax = 0x0003;
    int386(0x10, &r, &r);
}

void draw_text(int x, int y, char* str, int textColor) {
    union REGS r;
    while (*str != '\0') {
        r.h.ah = 0x02;
        r.h.bh = 0;
        r.h.dh = (unsigned char)y;
        r.h.dl = (unsigned char)x;
        int386(0x10, &r, &r);
        r.h.ah = 0x09;
        r.h.al = *str++;
        r.h.bh = 0;
        r.h.bl = textColor; /* Standard white in most palettes */
        r.w.cx = 1;
        int386(0x10, &r, &r);
        x++;
    }
}

int main(int argc, char *argv[]) {
    float x_test = 42.1234f;
    volatile float res;
    int32_t i, step, iterations = 1000L;
    clock_t start, end;
    double t_fix, t_raw;
    int use_grayscale = 1, textColor = 255;

    /* Parse Arguments */
    if (argc > 1) {
        /* Convert the first argument string to a long */
        int32_t custom_val = atol(argv[1]); 
        if (custom_val > 0) {
            iterations = custom_val;
        }
        
        /* Check the second argument for the color flag */
        if (argc > 2 && strcmp(argv[2], "color") == 0) {
            use_grayscale = 0;
            textColor = 15;
        }
    }

    step = iterations / 10;
    if (step == 0) step = 1;

    printf("--- 32-bit Fast InvSqrt Benchmark ---\n");
    printf("Mode: %s\n", use_grayscale ? "Grayscale" : "Color");
    printf("Running %ld iterations...\n\n", iterations);

    /* 1. Standard sqrt */
    printf("1. Standard (1/sqrt): ");
    fflush(stdout);
    start = clock();
    for (i=0; i<iterations; i++) {
        res = 1.0f / (float)sqrt(x_test + (float)i * 0.00001f);
        if (i % step == 0) { printf("."); fflush(stdout); }
    }
    end = clock();
    printf(" %ld ms\n", (long)(end - start) * 1000 / CLOCKS_PER_SEC);

    /* 2. Fast (Newton-Raphson) */
    printf("2. Newton-Raphson:    ");
    fflush(stdout);
    start = clock();
    for(i=0; i<iterations; i++) {
        res = Q_rsqrt(x_test + (float)i * 0.00001f);  
        if (i % step == 0) { printf("."); fflush(stdout); }
    } 
    end = clock();
    printf(" %ld ms\n", (long)(end - start) * 1000 / CLOCKS_PER_SEC);

    /* 3. Fast (BIT-HACK only) */
    printf("3. Fast (BIT-HACK):   ");
    fflush(stdout);
    start = clock();
    for(i=0; i<iterations; i++) {
        res = Q_rsqrt_fast(x_test + (float)i * 0.00001f);
        if (i % step == 0) { printf("."); fflush(stdout); }
    }
    end = clock();
    printf(" %ld ms\n", (long)(end - start) * 1000 / CLOCKS_PER_SEC);

    printf("\nPress any key for visual test (ESC to exit)... ");
    fflush(stdout);

    if (getch() == 27) {
        printf("\nAborted by user.\n");
        return 0; 
    }

    set_vga();
    
    /* Set Palette based on Flag */
    outp(0x03C8, 0);
    for (i = 0; i < 256; i++) {
        if (use_grayscale) {
            outp(0x03C9, i / 4); // R
            outp(0x03C9, i / 4); // G
            outp(0x03C9, i / 4); // B
        }
    }

    /* Draw bands */
    {
        byte* p = vga_mem;
        int py, px, section;
        float dy, dy2, dx, d2, inv;
        for (py = 0; py < 200; py++) {
            dy = (float)(py - 100);
            dy2 = dy * dy;

            for (px = 0; px < 320; px++) {
                section = min(px / 106, 2);
                dx = (float)(px - ((section * 106) + 53));
                d2 = (dx * dx + dy2) + 0.5f;
                
                if (section == 0)      
                    inv = 1.0f / (float)sqrt(d2);
                else if (section == 1) 
                    inv = Q_rsqrt(d2);
                else                   
                    inv = Q_rsqrt_fast(d2);

                *p++ = (byte)(inv * 800) % 255;
            }
        }
    }

    draw_text(3, 1, "CPU/FPU", textColor);
    draw_text(17, 1, "NEWTON", textColor);
    draw_text(29, 1, "BIT-HACK", textColor);

    getch();

    /* Clean exit to DOS */
    memset(vga_mem, 0, 64000);
    outp(0x03C8, 0);
    outp(0x03C9, 0); outp(0x03C9, 0); outp(0x03C9, 0);
    set_txt();
    _fpreset();
    
    printf("\nBenchmark Complete. Returning to DOS...\n");
    return 0;
}
