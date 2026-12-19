#! /usr/bin/env python3
#
# SPDX-License-Identifier: MIT
#

import sys
import argparse
import json
import textwrap
import re
from pathlib import Path

HANDLERS = {
    "on_create": {
        "args": [
            ("map_handle_t", "map"),
            ("struct mob_create_args const*", "args"),
        ],
        "ret": ("bool", "false"),
    },
    "on_arrived": {
        "args": [("map_handle_t", "map")],
    },
    "on_destroy": {},
    "on_player_collision": {},
    "on_weapon_collision": {},
    "on_process": {
        "args": [("map_handle_t", "map")],
    },
}


def write_handler(config, header_f, code_f, name, args=(), ret=("void", "")):
    handler_args = ["mob_handle_t h"]
    invoke_args = ["h"]
    for typ, n in args:
        handler_args.append(f"{typ} {n}")
        invoke_args.append(n)

    return_type, unused_ret = ret

    code_f.write(textwrap.dedent(f"""\
        {return_type} mob_{name}(enum mob_type type, {', '.join(handler_args)}) {{
            switch (type) {{
                case MOB_UNUSED:
                    return {unused_ret};
        """))

    for idx, mob in enumerate(config["mobs"], start=1):
        fn = f"mob_{mob['name']}_{name}"
        code_f.write(f"        case MOB_{mob['name'].upper()}:\n")
        code_f.write(f"            return {fn}({', '.join(invoke_args)});\n")

        header_f.write(f"{return_type} {fn}({', '.join(handler_args)});\n")

    code_f.write(textwrap.dedent(f"""\
            }}
        }}

        """))


def main():
    parser = argparse.ArgumentParser(description="Generate MOB data")
    parser.add_argument(
        "config",
        help="MOB input JSON file",
        type=Path,
    )
    parser.add_argument(
        "--type-header",
        help="Type header output file",
        type=Path,
        required=True,
    )
    parser.add_argument(
        "--handler-header",
        help="Handler header output file",
        type=Path,
        required=True,
    )
    parser.add_argument(
        "--code",
        help="C output file",
        type=Path,
        required=True,
    )

    args = parser.parse_args()

    with args.config.open("r") as config_f, args.type_header.open(
        "w"
    ) as type_header_f, args.handler_header.open(
        "w"
    ) as handler_header_f, args.code.open(
        "w"
    ) as code_f:
        config = json.load(config_f)

        type_guard = re.sub(r"[^0-9A-Z]", "_", args.type_header.name.upper())
        type_header_f.write(textwrap.dedent(f"""\
            #ifndef {type_guard}
            #define {type_guard}

            #include <stdint.h>

            enum mob_type : uint8_t {{
                MOB_UNUSED = 0,
            """))

        for idx, mob in enumerate(config["mobs"], start=1):
            name = mob["name"]
            type_header_f.write(f"    MOB_{name.upper()} = {idx},\n")

        type_header_f.write(textwrap.dedent(f"""\
            }};

            #endif
            """))

        handler_guard = re.sub(r"[^0-9A-Z]", "_", args.handler_header.name.upper())
        handler_header_f.write(textwrap.dedent(f"""\
            #ifndef {handler_guard}
            #define {handler_guard}

            #include <stdbool.h>

            #include "{args.type_header.name}"
            #include "mobs.h"

            """))

        code_f.write(textwrap.dedent(f"""\
            #include "mobs.h"
            #include "{args.type_header.name}"
            #include "{args.handler_header.name}"

            """))

        for name, a in HANDLERS.items():
            write_handler(config, handler_header_f, code_f, name, **a)

        code_f.write(textwrap.dedent(f"""\
            void mob_types_init(void) {{
            """))

        for idx, mob in enumerate(config["mobs"], start=1):
            fn = f"mob_{mob['name']}_init"
            code_f.write(f"    {fn}();\n")
            handler_header_f.write(f"void {fn}(void);\n")

        code_f.write("}\n")

        handler_header_f.write("#endif\n")

    return 0


if __name__ == "__main__":
    sys.exit(main())
