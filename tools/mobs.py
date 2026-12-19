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

        code_f.write(textwrap.dedent(f"""\
            void mob_on_arrived(enum mob_type type, mob_handle_t h, map_handle_t map) {{
                switch (type) {{
                    case MOB_UNUSED:
                        break;
            """))

        for idx, mob in enumerate(config["mobs"], start=1):
            fn = f"mob_{mob['name']}_on_arrived"
            code_f.write(f"        case MOB_{mob['name'].upper()}:\n")
            code_f.write(f"            {fn}(h, map);\n")
            code_f.write(f"            break;\n")

            handler_header_f.write(f"void {fn}(mob_handle_t h, map_handle_t map);\n")

        code_f.write(textwrap.dedent(f"""\
                }}
            }}

            bool mob_on_create(enum mob_type type, mob_handle_t h, map_handle_t map,
                               struct mob_create_args const* args) {{
                switch(type) {{
                    case MOB_UNUSED:
                        return false;
            """))

        for idx, mob in enumerate(config["mobs"], start=1):
            fn = f"mob_{mob['name']}_on_create"
            code_f.write(f"        case MOB_{mob['name'].upper()}:\n")
            code_f.write(f"            return {fn}(h, map, args);\n")

            handler_header_f.write(
                f"bool {fn}(mob_handle_t h, map_handle_t map, struct mob_create_args const* args);\n"
            )

        code_f.write(textwrap.dedent(f"""\
                }}
            }}

            void mob_on_destroy(enum mob_type type, mob_handle_t h) {{
                switch(type) {{
                    case MOB_UNUSED:
                        break;
            """))

        for idx, mob in enumerate(config["mobs"], start=1):
            fn = f"mob_{mob['name']}_on_destroy"
            code_f.write(f"        case MOB_{mob['name'].upper()}:\n")
            code_f.write(f"            {fn}(h);\n")
            code_f.write(f"            break;\n")

            handler_header_f.write(f"void {fn}(mob_handle_t h);\n")

        code_f.write(textwrap.dedent(f"""\
                }}
            }}

            void mob_on_process(enum mob_type type, mob_handle_t h, map_handle_t map) {{
                switch(type) {{
                    case MOB_UNUSED:
                        break;
            """))

        for idx, mob in enumerate(config["mobs"], start=1):
            fn = f"mob_{mob['name']}_on_process"
            code_f.write(f"        case MOB_{mob['name'].upper()}:\n")
            code_f.write(f"            {fn}(h, map);\n")
            code_f.write(f"            break;\n")

            handler_header_f.write(f"void {fn}(mob_handle_t h, map_handle_t map);\n")

        code_f.write(textwrap.dedent(f"""\
                }}
            }}

            void mob_on_player_collision(enum mob_type type, mob_handle_t h) {{
                switch(type) {{
                    case MOB_UNUSED:
                        break;
            """))

        for idx, mob in enumerate(config["mobs"], start=1):
            fn = f"mob_{mob['name']}_on_player_collision"
            code_f.write(f"        case MOB_{mob['name'].upper()}:\n")
            code_f.write(f"            {fn}(h);\n")
            code_f.write(f"            break;\n")

            handler_header_f.write(f"void {fn}(mob_handle_t h);\n")

        code_f.write(textwrap.dedent(f"""\
                }}
            }}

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
