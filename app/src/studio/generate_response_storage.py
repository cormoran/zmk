# Copyright (c) 2026 The ZMK Contributors
# SPDX-License-Identifier: MIT

"""Size the Studio response buffer from target objects before linking."""

from pathlib import Path
import subprocess
import sys


def response_sizes(nm, archives):
    symbols = subprocess.check_output([nm, "-S", "-t", "d", *archives], text=True)
    for line in symbols.splitlines():
        fields = line.split()
        if fields and fields[-1].startswith("zmk_response_size_"):
            _, size, _, name = fields
            yield int(size), name


if __name__ == "__main__":
    output, nm, *archives = sys.argv[1:]
    # With no custom responses the linker discards this unreferenced definition.
    size, name = max(response_sizes(nm, archives), default=(0, "no custom responses"))
    print(f"Studio shared response: {size} bytes ({name})")
    Path(output).write_text(
        "#include <zephyr/types.h>\n"
        f"_Alignas(z_max_align_t) uint8_t zmk_rpc_shared_response[{max(size, 1)}];\n"
        f"const size_t zmk_rpc_shared_response_size = {size};\n"
    )
