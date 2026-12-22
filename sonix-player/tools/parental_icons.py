#!/usr/bin/env python3
"""
Rasterises the parental controls' own icons into src/gui/parental/parentalicons.c
and .h, with the renderer of svg_to_lvgl.py and in the same format.

A file of their own, so that icons.c, which upstream generates again with every
icon it adds, never conflicts over them. Needs what svg_to_lvgl.py needs:

    python3 tools/parental_icons.py
"""

import os

import svg_to_lvgl as base

OUT = os.path.join(base.REPO_ROOT, "src", "gui", "parental", "parentalicons")

# (svg file, C identifier, pixel size), as in svg_to_lvgl.py.
ICONS = [
    ("lock.svg", "parental_lock", 28),               # a row that asks for the code
    ("lock-large.svg", "parental_lock_large", 72),   # the first-start notice
    ("pencil-large.svg", "parental_pencil_large", 72),  # the recovery code page
]

HEADER = (
    "/*\n"
    " * GENERATED FILE -- do not edit by hand.\n"
    " * Produced from the SVGs in assets/icons by tools/parental_icons.py.\n"
    " *\n"
    " * White ARGB8888 bitmaps: tint them with lv_obj_set_style_image_recolor().\n"
    " */\n\n"
)


def main():
    c = [HEADER, '#include "parentalicons.h"\n\n#include <stdint.h>\n']
    h = [HEADER, '#ifndef PARENTALICONS_H\n#define PARENTALICONS_H\n\n#include "lvgl/lvgl.h"\n\n']
    for filename, name, size in ICONS:
        data, w, height = base.render(os.path.join(base.ICON_DIR, filename), size)
        c.append(
            "\n// %s, %dx%d\n"
            "static const uint8_t icon_%s_data[] = {\n%s\n};\n\n"
            "const lv_image_dsc_t icon_%s = {\n"
            "\t.header = {\n"
            "\t\t.magic = LV_IMAGE_HEADER_MAGIC,\n"
            "\t\t.cf = LV_COLOR_FORMAT_ARGB8888,\n"
            "\t\t.w = %d,\n"
            "\t\t.h = %d,\n"
            "\t\t.stride = %d,\n"
            "\t},\n"
            "\t.data_size = sizeof(icon_%s_data),\n"
            "\t.data = icon_%s_data,\n"
            "};\n"
            % (filename, w, height, name, base.c_array(data), name, w, height, w * 4, name, name)
        )
        h.append("extern const lv_image_dsc_t icon_%s;\n" % name)
    h.append("\n#endif // PARENTALICONS_H\n")
    for ext, parts in ((".c", c), (".h", h)):
        with open(OUT + ext, "w") as f:
            f.write("".join(parts))
        print("wrote %s%s" % (OUT, ext))


if __name__ == "__main__":
    main()
