"""Generate only missing mip ranges, retaining the levels the game renders."""
from harness import function, read
from test_android_ce_texture_cache import run_c


def test_noncontiguous_rendered_mips(tmp_path):
    prepare = function(read("port/linux/src/d3d8_gl.c"), "render_target_prepare_mips")
    run_c(tmp_path, r"""
#include <assert.h>
typedef int GLint;
enum { GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, GL_TEXTURE_BASE_LEVEL };
struct render_target_entry {
    unsigned long levels, max_level, mip_rendered_mask, mip_valid_mask;
    struct { unsigned int texture; } target;
};
static int base, top, writes, binds;
static void glBindTexture(int type, unsigned int texture) { ++binds; }
static void glTexParameteri(int type, int parameter, int value) {
    if (parameter == GL_TEXTURE_BASE_LEVEL) base = value;
    else top = value;
}
static void glGenerateMipmap(int type) {
    int i;
    for (i = base + 1; i <= top; ++i) writes |= 1 << i;
}
static void xgpu_gl_state_invalidate(void) {}
""" + prepare + r"""
int main(void) {
    struct render_target_entry entry = {5, 4, 5, 5, {7}};
    render_target_prepare_mips(&entry, 5);
    assert(writes == ((1 << 1) | (1 << 3) | (1 << 4)));
    assert(base == 0 && top == 4 && entry.mip_valid_mask == 31);
    render_target_prepare_mips(&entry, 5);
    assert(binds == 1);
    writes = 0;
    render_target_prepare_mips(&entry, 2);
    assert(!writes && base == 0 && top == 1);
    return 0;
}
""")
