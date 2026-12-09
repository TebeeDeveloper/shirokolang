/* fmt.c */
#include "../shiroko.h"
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <math.h>

static bool is_valid_rodata_str(const ShrProgram *prog, ShrSlot v) {
	if (v.tag != SHR_VAL_RODATA) return false;
	if (!prog || !prog->rodata || prog->hdr.rodata_size == 0) return false;
	if (v.as.rodata_ref.len == 0) return false;
	if ((size_t)v.as.rodata_ref.off + (size_t)v.as.rodata_ref.len > prog->hdr.rodata_size) return false;
	for (uint16_t i = 0; i < v.as.rodata_ref.len; i++) {
		unsigned char ch = (unsigned char)prog->rodata[v.as.rodata_ref.off + i];
		if (ch < 0x20 && ch != '\n' && ch != '\r' && ch != '\t') return false;
	}
	return true;
}

static const ShrListObj *as_vm_list(const ShrVm *vm, ShrSlot v) {
	if (!vm || v.tag != SHR_VAL_LIST || !v.as.list) return nullptr;
	for (size_t i = 0; i < vm->list_count; i++) {
		if (vm->lists[i] == v.as.list) {
			return vm->lists[i];
		}
	}
	return nullptr;
}

static void print_slot(const ShrVm *vm, ShrSlot v);

static bool try_print_list(const ShrVm *vm, ShrSlot v) {
	const ShrListObj *lst = as_vm_list(vm, v);
	if (!lst) return false;

	putchar('[');
	for (size_t i = 0; i < lst->len; i++) {
		if (i > 0) printf(", ");
		ShrSlot item = lst->items[i];
		if (item.tag != SHR_VAL_NONE) {
			print_slot(vm, item);
		} else if (lst->elem_type == SHR_TY_F64 || lst->elem_type == SHR_TY_F32) {
			printf("%g", lst->elem_type == SHR_TY_F32 ? (double)item.as.f32 : item.as.f64);
		} else if (lst->elem_type == SHR_TY_BOOL) {
			printf("%s", item.as.b ? "true" : "false");
		} else if (lst->elem_type == SHR_TY_STRING) {
			print_slot(vm, item);
		} else {
			printf("%d", item.as.i32);
		}
	}
	putchar(']');
	return true;
}

static void print_slot(const ShrVm *vm, ShrSlot v) {
	if (try_print_list(vm, v)) {
		return;
	}
	if (vm && vm->prog && is_valid_rodata_str(vm->prog, v)) {
		printf("%.*s", (int)v.as.rodata_ref.len,
			(const char *)(vm->prog->rodata + v.as.rodata_ref.off));
		return;
	}

	switch (v.tag) {
		case SHR_VAL_I32:
			printf("%d", v.as.i32);
			return;
		case SHR_VAL_I64:
			printf("%lld", (long long)v.as.i64);
			return;
		case SHR_VAL_U32:
			printf("%u", v.as.u32);
			return;
		case SHR_VAL_U64:
			printf("%llu", (unsigned long long)v.as.u64);
			return;
		case SHR_VAL_U8:
			printf("%u", (unsigned int)v.as.u8);
			return;
		case SHR_VAL_F32:
			printf("%g", (double)v.as.f32);
			return;
		case SHR_VAL_F64:
			printf("%g", v.as.f64);
			return;
		case SHR_VAL_BOOL:
			printf("%s", v.as.b ? "true" : "false");
			return;
		case SHR_VAL_PTR:
			printf("%p", v.as.ptr);
			return;
		case SHR_VAL_NONE:
		case SHR_VAL_RODATA:
		case SHR_VAL_LIST:
		default:
			break;
	}

	if (v.as.i32 >= -1000000000 && v.as.i32 <= 1000000000) {
		printf("%d", v.as.i32);
		return;
	}
	if (isfinite(v.as.f64) && fabs(v.as.f64) >= 1e-100 && fabs(v.as.f64) <= 1e100) {
		printf("%g", v.as.f64);
		return;
	}
	printf("%lld", (long long)v.as.i64);
}

static ShrSlot get_arg_at(const ShrVm *vm, uint8_t argv, uint8_t idx) {
	if (!vm || !vm->caller_fp) return (ShrSlot){0};
	if (idx < vm->arg_count) {
		return vm->caller_fp[vm->arg_slots[idx]];
	}
	return vm->caller_fp[(uint8_t)(argv + idx)];
}

void println(ShrVm *vm, uint8_t argc, uint8_t argv, ShrSlot *slot) {
	(void)slot;
	if (!vm || !vm->prog) {
		if (vm) vm->ok = false;
		return;
	}
	if (argc == 0) {
		putchar('\n');
		return;
	}

	ShrSlot first = get_arg_at(vm, argv, 0);

	if (is_valid_rodata_str(vm->prog, first)) {
		const char *s = (const char *)(vm->prog->rodata + first.as.rodata_ref.off);
		size_t len = first.as.rodata_ref.len;
		uint8_t next_arg = 1;

		for (size_t i = 0; i < len; i++) {
			if (i + 1 < len && s[i] == '{' && s[i + 1] == '}' && next_arg < argc) {
				print_slot(vm, get_arg_at(vm, argv, next_arg));
				next_arg++;
				i++;
			} else {
				putchar(s[i]);
			}
		}
		for (; next_arg < argc; next_arg++) {
			putchar(' ');
			print_slot(vm, get_arg_at(vm, argv, next_arg));
		}
	} else {
		for (uint8_t i = 0; i < argc; i++) {
			if (i > 0) putchar(' ');
			print_slot(vm, get_arg_at(vm, argv, i));
		}
	}

	putchar('\n');
}
