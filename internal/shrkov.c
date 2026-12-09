/* shrkov.c */
#include "opcode.h"
#include "parser.h"
#include "sema.h"
#include "codegen.h"
#include "bc_writer.h"
#include "vm.h"
#include "module.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *read_entire_file(const char *path, size_t *out_len) {
    if (!path) return NULL;

    FILE *fp = fopen(path, "rb");
    if (!fp) {
        fprintf(stderr, "shrkov: cannot open '%s'\n", path);
        return NULL;
    }

    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return NULL;
    }

    long sz = ftell(fp);
    if (sz < 0) {
        fclose(fp);
        return NULL;
    }
    rewind(fp);

    size_t size = (size_t)sz;
    char *buf = malloc(size + 1);
    if (!buf) {
        fclose(fp);
        return NULL;
    }

    size_t n = fread(buf, 1, size, fp);
    buf[n] = '\0';
    fclose(fp);

    if (out_len) *out_len = n;
    return buf;
}

/* Chuyen quyen so huu buffer tu ShrBcWriter sang ShrProgram (khong copy) */
static bool program_take_bc_writer(ShrProgram *p, ShrBcWriter *w) {
    if (!p || !w) return false;
    memset(p, 0, sizeof(*p));

    if (w->rodata_size > UINT16_MAX ||
        w->module_count > UINT16_MAX ||
        w->func_count > UINT16_MAX ||
        w->code_size > UINT16_MAX) {
        fprintf(stderr, "shrkov: bytecode section exceeds uint16_t limit\n");
        return false;
    }

    p->hdr = (ShrBcHeader){
        .magic        = { SHRBC_MAGIC_0, SHRBC_MAGIC_1, SHRBC_MAGIC_2, SHRBC_MAGIC_3 },
        .version      = 1,
        .flags        = 0,
        .rodata_size  = (uint16_t)w->rodata_size,
        .module_count = (uint16_t)w->module_count,
        .func_count   = (uint16_t)w->func_count,
        .code_size    = (uint16_t)w->code_size,
    };

    p->rodata  = w->rodata;
    p->modules = w->modules;
    p->funcs   = w->funcs;
    p->code    = w->code;

    /* Ngat quyen so huu o bc_writer de tranh free 2 lan */
    w->rodata       = NULL;
    w->rodata_size  = 0;
    w->modules      = NULL;
    w->module_count = 0;
    w->funcs        = NULL;
    w->func_count   = 0;
    w->code         = NULL;
    w->code_size    = 0;

    return true;
}

int main(int argc, char **argv) {
    bool is_run = true;
    const char *src_path = NULL;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-S") == 0) {
            is_run = false;
        } else if (argv[i][0] == '-') {
            fprintf(stderr, "shrkov: unknown option '%s'\n", argv[i]);
            return 1;
        } else if (!src_path) {
            src_path = argv[i];
        } else {
            fprintf(stderr, "usage: shrkov [-S] <file.shrko>\n");
            return 1;
        }
    }

    if (!src_path) {
        fprintf(stderr, "usage: shrkov [-S] <file.shrko>\n");
        return 1;
    }

    int exit_code = 1;
    size_t src_len = 0;
    char *src = read_entire_file(src_path, &src_len);
    if (!src) return 1;

    ShrParser parser;
    ShrProgramAst prog_ast = {0};
    ShrCodegen cg = {0};
    bool cg_inited = false;
    ShrProgram prog = {0};
    bool prog_loaded = false;

    shr_parser_init(&parser, src, src_len);
    if (!shr_parse_program(&parser, &prog_ast)) {
        fprintf(stderr, "parse error (line %d): %s\n", parser.err_line, parser.err_msg);
        goto cleanup;
    }

    ShrSema sema;
    shr_sema_init(&sema);
    if (!shr_sema_analyze(&sema, &prog_ast)) {
        fprintf(stderr, "sema error (line %d): %s\n", sema.err_line, sema.err_msg);
        goto cleanup;
    }

    shr_codegen_init(&cg);
    cg_inited = true;
    if (!shr_codegen_emit_program(&cg, &prog_ast)) {
        fprintf(stderr, "shrkov: codegen failed for '%s'\n", src_path);
        goto cleanup;
    }

    if (!program_take_bc_writer(&prog, &cg.bc)) {
        fprintf(stderr, "shrkov: failed to load bytecode into VM program\n");
        goto cleanup;
    }
    prog_loaded = true;

    /* Giai phong som AST, source va codegen sau khi da lay bytecode */
    shr_codegen_free(&cg);
    cg_inited = false;
    shr_program_ast_free(&prog_ast);
    memset(&prog_ast, 0, sizeof(prog_ast));
    free(src);
    src = NULL;

    if (!is_run) {
        exit_code = 0;
        goto cleanup;
    }

    ShrModuleTable mods = {0};
    if (!shr_module_table_init(&mods, argv[0])) {
        fprintf(stderr, "shrkov: failed to initialize module table\n");
        goto cleanup;
    }

    ShrVm vm;
    shr_vm_init(&vm, &prog);
    vm.mods = &mods;

    if (shr_vm_run_entry(&vm)) {
        exit_code = 0;
    }

cleanup:
    if (prog_loaded) shr_program_unload(&prog);
    if (cg_inited) shr_codegen_free(&cg);
    shr_program_ast_free(&prog_ast);
    free(src);
    return exit_code;
}
