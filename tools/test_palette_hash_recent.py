"""Writable palette locks invalidate cached variants, including after counter wrap."""
from harness import function, read
from test_android_ce_texture_cache import run_c


def test_palette_generations(tmp_path):
    source = read("port/linux/src/d3d8_resources.c")
    counter = function(source, "next_palette_generation")
    code = """
#include <limits.h>
#define WINAPI
#define D3DLOCK_READONLY 16
typedef unsigned long DWORD, D3DCOLOR;
typedef struct { DWORD Data, Lock; } D3DPalette;
static D3DCOLOR pixels[256];
static int writes;
static void *resource_data(DWORD data) { return data ? pixels : 0; }
static void memory_watch_prepare_write(void *p, unsigned long size) { ++writes; }
"""
    # Start one step before wrap so both reserved generations are exercised.
    code += counter.replace("generation = 1;", "generation = ULONG_MAX - 1;")
    code += function(source, "D3DPalette_Lock").replace("WINAPI ", "")
    run_c(tmp_path, code + """
int main(void) {
    D3DPalette p = {1, 17}; D3DCOLOR *colors;
    D3DPalette_Lock(&p, &colors, D3DLOCK_READONLY);
    if (p.Lock != 17 || writes || colors != pixels) return 1;
    D3DPalette_Lock(&p, &colors, 0);
    if (p.Lock != ULONG_MAX || writes != 1) return 2;
    D3DPalette_Lock(&p, &colors, 0);
    return p.Lock != 2 || writes != 2;
}
""")
