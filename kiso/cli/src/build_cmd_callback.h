// Copyright 2026 Podchara Phanthakhot
// SPDX-License-Identifier: Apache-2.0

#ifndef BUILD_CMD_CALLBACK_H
#define BUILD_CMD_CALLBACK_H

#include <stdio.h>
#include <string.h>
#include <stdint.h>

#include "args.h"
#include "kiso/kiso_magic.h"
#include "kiso/runtime_footer.h"

#if __linux__
    #include <sys/stat.h>
#endif

static constexpr unsigned char runtime_bin[] = {
#embed "kiso_runtime" // NOLINT(bugprone-string-literal-with-embedded-nul)
};

#define CHUNK_SIZE 65536

static bool CopyStream(FILE *dest, FILE *src) {
    uint8_t buffer[CHUNK_SIZE];
    size_t bytes_read;

    while ((bytes_read = fread(buffer, 1, sizeof(buffer), src)) > 0) {
        if (fwrite(buffer, 1, bytes_read, dest) != bytes_read) {
            return false; // Write error
        }
    }

    return ferror(src) == 0;
}

static int BuildCmdCallback(char *cmd_name, ArgParser *cmd_parser) {
    const int args_i = ap_count_args(cmd_parser);

    if (args_i > 2) {
        fprintf(stderr, "error: Too many arguments\n");
        return 1;
    }

    if (args_i <= 1) {
        fprintf(stderr, "error: Too few arguments\n");
        return 1;
    }

    const char *path = ap_get_arg_at_index(cmd_parser, 0);
    const char *output = ap_get_arg_at_index(cmd_parser, 1);
    const size_t output_len = strlen(output);

    if (output_len == 0) {
        fprintf(stderr, "error: Output cannot be blank\n");
        return 1;
    }

    if (output[output_len - 1] == '/' || output[output_len - 1] == '\\') {
        fprintf(stderr, "error: Output cannot be a directory\n");
        return 1;
    }

    FILE *src = fopen(path, "rb");
    if (!src) {
        perror("Failed to open .kiso file");
        return 1;
    }

    FILE *dest = fopen(output, "wb");
    if (!dest) {
        perror("Failed to open output file");
        fclose(src);
        return 1;
    }

    int result = 1;

    if (fwrite(runtime_bin, 1, sizeof(runtime_bin), dest)
        != sizeof(runtime_bin)) {
        perror("Failed to write runtime binary");
        goto cleanup;
    }

    const long zip_offset = ftell(dest);
    if (zip_offset < 0) {
        perror("Failed to get ZIP offset");
        goto cleanup;
    }

    if (!CopyStream(dest, src)) {
        perror("Failed while copying .kiso file");
        goto cleanup;
    }

    const long zip_end = ftell(dest);
    if (zip_end < 0 || zip_end < zip_offset) {
        perror("Failed to get ZIP size");
        goto cleanup;
    }

    const uint64_t zip_size = (uint64_t)(zip_end - zip_offset);

    KisoRuntimeFooter footer = {0};

    memcpy(footer.magic, kiso_magic, sizeof(footer.magic));

    footer.zip_offset = (uint64_t)zip_offset;
    footer.zip_size = zip_size;

    if (fwrite(&footer, sizeof(footer), 1, dest) != 1) {
        perror("Failed to write runtime footer");
        goto cleanup;
    }

    if (chmod(output, 0755) != 0) {
        perror("Failed to set executable permissions");
        return 1;
    }

#ifdef __linux__
    if (chmod(output, 0755) != 0) {
        perror("Failed to set executable permissions");
        return 1;
    }
#endif

    result = 0;

cleanup:
    fclose(src);
    if (fclose(dest) != 0) {
        perror("Failed to close output file");
        result = 1;
    }
    if (result == 0) {
        printf("Wrote executable binary at %s\n", output);
    }
    return result;
}

#endif // BUILD_CMD_CALLBACK_H
