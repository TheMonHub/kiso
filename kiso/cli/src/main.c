// Copyright 2026 Podchara Phanthakhot
// SPDX-License-Identifier: Apache-2.0

#include <stdio.h>

#include <args.h>
#include "kiso/version.h"
#include "new_cmd_callback.h"
#include "update_cmd_callback.h"
#include "run_cmd_callback.h"
#include "pack_cmd_callback.h"
#include "build_cmd_callback.h"

static int VersionCmdCallback(char* cmd_name, ArgParser* cmd_parser) {
#if defined(PROJECT_VERSION_TAG)
    printf("kiso version " PROJECT_VERSION_STRING "-" PROJECT_VERSION_TAG "\n");
#else
    printf("kiso version " PROJECT_VERSION_STRING "\n");
#endif

    if (!ap_found(cmd_parser, "build")) {
        return 0;
    }

    printf("version number: %u\n", kProjectVersionNumber);
    printf("commit: " PROJECT_GIT_COMMIT_HASH_LONG "\n");
    printf("branch: " PROJECT_GIT_BRANCH "\n");
    printf("luaJIT version: %s\n", LUAJIT_VERSION "." LUAJIT_TIMESTAMP);
    return 0;
}

int main(const int argc, char *argv[]) {
    ArgParser* parser = ap_new_parser();
    if (!parser) {
        return 1;
    }

    ap_set_helptext(parser, "usage: kiso [-v | --version] [-h | --help] <command> [<args>]\n"
                            "\n"
                            "Available commands:\n"
                            "   new        Create a new project\n"
                            "   update     Update the project's .kiso directory\n"
                            "   run        Run a project from a folder or .kiso file\n"
                            "   pack       Pack a project into a .kiso file\n"
                            "   build      Build a project from a .kiso file\n"
                            "   version    Show the current version of KISO\n"
                            "See 'kiso help <command>' to read about a specific subcommand."
    );
#if defined(PROJECT_VERSION_TAG)
    ap_set_version(parser, "kiso version " PROJECT_VERSION_STRING "-" PROJECT_VERSION_TAG);
#else
    ap_set_version(parser, "kiso version " PROJECT_VERSION_STRING);
#endif

    ArgParser *version_cmd_parser = ap_new_cmd(parser, "version");
    if (!version_cmd_parser) {
        return 1;
    }

    ap_set_helptext(version_cmd_parser, "usage: kiso version [-b | --build]\n"
                                        "\n"
                                        "Description:\n"
                                        "   Show the current version of KISO\n"
                                        "\n"
                                        "Options:\n"
                                        "   -b, --build  Show build information");
    ap_add_flag(version_cmd_parser, "b build");
    ap_set_cmd_callback(version_cmd_parser, VersionCmdCallback);

    ArgParser *new_cmd_parser = ap_new_cmd(parser, "new");
    if (!new_cmd_parser) {
        return 1;
    }

    ap_set_helptext(new_cmd_parser, "usage: kiso new [-n | --dry-run] [-v | --verbose] <name>\n"
                                    "\n"
                                    "Description:\n"
                                    "   Create a new project.\n"
                                    "   A new directory will be created with the given name in\n"
                                    "   the current directory.\n"
                                    "\n"
                                    "Arguments:\n"
                                    "   name           Name of the project\n"
                                    "\n"
                                    "Options:\n"
                                    "   -n, --dry-run  Do not create any files and directories\n"
                                    "   -v, --verbose  Print verbose output");
    ap_add_flag(new_cmd_parser, "n dry-run");
    ap_add_flag(new_cmd_parser, "v verbose");
    ap_set_cmd_callback(new_cmd_parser, NewCmdCallback);

    ArgParser *update_cmd_parser = ap_new_cmd(parser, "update");
    if (!update_cmd_parser) {
        return 1;
    }

    ap_set_helptext(new_cmd_parser, "usage: kiso update [-n | --dry-run] [-v | --verbose] [<path>]\n"
                            "\n"
                            "Description:\n"
                            "   Update the project's KISO configuration files.\n"
                            "   Defaults to current directory if not specified.\n"
                            "   Creates the .kiso directory if it does not exist and\n"
                            "   overwrites existing KISO Lua definitions and the\n"
                            "   kiso.yaml schema with the versions this KISO cli has.\n"
                            "\n"
                            "Arguments:\n"
                            "   path           Path to the project\n"
                            "\n"
                            "Options:\n"
                            "   -n, --dry-run  Do not create any files and directories\n"
                            "   -v, --verbose  Print verbose output");
    ap_add_flag(update_cmd_parser, "n dry-run");
    ap_add_flag(update_cmd_parser, "v verbose");
    ap_set_cmd_callback(update_cmd_parser, UpdateCmdCallback);

    ArgParser *run_cmd_parser = ap_new_cmd(parser, "run");
    if (!run_cmd_parser) {
        return 1;
    }

    ap_set_helptext(run_cmd_parser, "usage: kiso run [<path>] [<args>]\n"
                                    "\n"
                                    "Description:\n"
                                    "   Run a KISO project from the given path.\n"
                                    "   Defaults to current directory if not specified.\n"
                                    "   Whether it's .kiso file or a project folder.\n"
                                    "   Any arguments passed after the path will be\n"
                                    "   passed through to the program.\n"
                                    "\n"
                                    "Arguments:\n"
                                    "   path           Path to the project or .kiso file\n"
                                    "   args           Arguments to pass through to the program\n"
                                    "\n"
                                    "Options:\n"
                                    "   none");
    ap_set_cmd_callback(run_cmd_parser, RunCmdCallback);

    ArgParser *pack_cmd_parser = ap_new_cmd(parser, "pack");
    if (!pack_cmd_parser) {
        return 1;
    }

    ap_set_helptext(pack_cmd_parser, "usage: kiso pack [-v | --verbose] [<path>] [-o <output> | --output <output>]\n"
                                         "\n"
                                         "Description:\n"
                                         "   Pack a KISO project from the given path.\n"
                                         "   Defaults to packing the current directory if not\n"
                                         "   specified.\n"
                                         "   Output to the current directory with the name of\n"
                                         "   the project with .kiso extension if output is not\n"
                                         "   specified.\n"
                                         "   If the output has a trailing '/', the file will be\n"
                                         "   created with the name of the project with .kiso\n"
                                         "   extension inside the specified output provided that\n"
                                         "   the directory exists.\n"
                                         "   Otherwise, pack the file to specified path.\n"
                                         "   This will overwrite any existing file.\n"
                                         "\n"
                                         "Arguments:\n"
                                         "   path             Path to the project\n"
                                         "\n"
                                         "Options:\n"
                                         "   -o, --output     Output directory\n"
                                         "   -v, --verbose    Print verbose output");
    ap_add_flag(pack_cmd_parser, "v verbose");
    ap_add_str_opt(pack_cmd_parser, "output o", "./");
    ap_set_cmd_callback(pack_cmd_parser, PackCmdCallback);

    ArgParser *build_cmd_parser = ap_new_cmd(parser, "build");
    if (!build_cmd_parser) {
        return 1;
    }

    ap_set_helptext(build_cmd_parser, "usage: kiso build <path> <output>\n"
                                     "\n"
                                     "Description:\n"
                                     "   Construct a portable executable that runs .kiso file\n"
                                     "   for the current environment (CPU Architecture, OS, etc).\n"
                                     "   The output must be a file path ideally with a file extension\n"
                                     "   used by the OS (e.g., Windows having .exe, Linux having none)\n"
                                     "   This will overwrite any existing file.\n"
                                     "\n"
                                     "Arguments:\n"
                                     "   path             Path to the .kiso file\n"
                                     "   output           Path to the output file\n"
                                     "\n"
                                     "Options:\n"
                                     "   none");
    ap_set_cmd_callback(build_cmd_parser, BuildCmdCallback);

    if (!ap_parse(parser, argc, argv)) {
        return 1;
    }

    const int exit_code = ap_get_cmd_exit_code(parser);

    if (!ap_found_cmd(parser)) {
        if (ap_count_args(parser) > 0) {
            printf("'%s' is not a kiso command. See 'kiso --help'.\n", ap_get_arg_at_index(parser, 0));
        } else {
            printf("%s\n", ap_get_helptext(parser));
        }
    }
    ap_free(parser);

    return exit_code;
}
