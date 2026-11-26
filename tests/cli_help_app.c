/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2023 - Present Romain Augier */
/* All rights reserved. */

/* Run by test_cli: exits from cli_parser_parse when -h/--help is on the command line */

#include "libromano/cli.h"

#include <stdio.h>

int main(int argc, char** argv)
{
    CLIParser parser;

    if(!cli_parser_init(&parser))
        return 2;

    cli_parser_set_program_info(&parser, "cli_help_app", "Autodetected help");
    cli_parser_add_arg(&parser, "input", 0, CLI_NO_SHORT_NAME, CLIArgMode_Positional, CLIArgType_Str, CLIArgAction_Store, "Input file path");
    cli_parser_add_arg(&parser, "verbose", 0, 'v', CLIArgMode_Optional, CLIArgType_Bool, CLIArgAction_StoreTrue, "Verbose output");
    cli_parser_autodetect_help(&parser);

    const bool parsed = cli_parser_parse(&parser, argc, argv);

    printf(parsed ? "parsed\n" : "failed\n");

    cli_parser_release(&parser);

    return parsed ? 0 : 3;
}
