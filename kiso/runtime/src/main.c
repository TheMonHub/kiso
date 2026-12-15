// Copyright 2026 Podchara Phanthakhot
// SPDX-License-Identifier: Apache-2.0

#include "kiso/runtime_footer.h"

#include <miniz.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "kiso/app.h"
#include "kiso/kiso_magic.h"

int main(int argc, char **argv)
{
    FILE *fp = fopen(argv[0], "rb");
    if (!fp) {
        fprintf(stderr, "init error: Failed to read current executable\n");
        return 1;
    }

    fseek(fp, 0, SEEK_END);
    const uint64_t file_size = (uint64_t)ftell(fp);

    KisoRuntimeFooter footer;

    fseek(fp, -(long)sizeof(KisoRuntimeFooter), SEEK_END);
    fread(&footer, sizeof(footer), 1, fp);

    if (memcmp(footer.magic, kiso_magic, 8) != 0) {
        fclose(fp);
        fprintf(stderr, "init error: Magic number mismatch\n");
        return 1;
    }

    if (footer.zip_offset > file_size ||
        footer.zip_size > file_size - footer.zip_offset ||
        footer.zip_offset + footer.zip_size + sizeof(KisoRuntimeFooter) != file_size) {
        fclose(fp);
        fprintf(stderr, "init error: Invalid footer information\n");
        return 1;
    }

    // We checked the data in the above code.
    // NOLINTNEXTLINE(clang-analyzer-optin.taint.TaintedAlloc)
    void *kaf_data = malloc((size_t)footer.zip_size);
    if (!kaf_data) {
        fclose(fp);
        fprintf(stderr, "init error: Failed to read allocate data\n");
        return 1;
    }

    fseek(fp, (long)footer.zip_offset, SEEK_SET);

    if (fread(kaf_data, 1, (size_t)footer.zip_size, fp) != footer.zip_size) {
        fclose(fp);
        free(kaf_data);
        fprintf(stderr, "init error: Failed to read KAF data\n");
        return 1;
    }

    fclose(fp);

    mz_zip_archive kaf = {0};

    if (!mz_zip_reader_init_mem(&kaf, kaf_data, (size_t)footer.zip_size, 0)) {
        free(kaf_data);
        fprintf(stderr, "init error: Failed to read KAF: %s\n", mz_zip_get_error_string(mz_zip_get_last_error(&kaf)));
        return 1;
    }

    const int status = RunApplication(&kaf, argc - 1, argv + 1);
    mz_zip_reader_end(&kaf);
    free(kaf_data);
    return status;
}
