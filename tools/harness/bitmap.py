"""Compile native bitmap swizzlers with the game's ILP32 texel widths."""
from harness import function


def swizzlers(source):
    parts = ["static unsigned long rasterizer_swizzle_x_mask, rasterizer_swizzle_y_mask, rasterizer_swizzle_z_mask;",
             function(source, "compute_swizzle_masks")]
    for dimensions in ("2d", "3d"):
        for suffix, ctype in (("byte", "uint8_t"), ("word", "uint16_t"), ("long", "int32_t")):
            routine = function(source, f"rasterizer_xbox_bitmap_swizzle{dimensions}_{suffix}")
            parts.append(routine.replace(f"(({suffix} ", f"(({ctype} "))
    # The engine compares its unsigned mask cursor with validated positive short dimensions.
    return "\n".join(['#pragma clang diagnostic push', '#pragma clang diagnostic ignored "-Wsign-compare"',
                      *parts, '#pragma clang diagnostic pop'])
