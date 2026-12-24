/* Reads and writes through a null pointer, as the DOS game made them.
 *
 * A null near pointer read the start of the data segment: four zero bytes, then Borland's
 * copyright text. The game relies on that in places (an empty string, a table not yet loaded).
 * Here the first 64 KB cannot be mapped, so a fault there is served from a stand-in segment
 * of the same shape and the program carries on. Each place it happens is logged once, with the
 * functions that called it.
 *
 * arm64 macOS emulates the faulting load or store. x64 Windows and Linux point the
 * instruction's address register at the segment, run the one instruction, and put the
 * register back. Elsewhere such an access still crashes.
 */
#ifdef __linux__
#define _GNU_SOURCE                             /* register names in ucontext.h */
#endif
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "backend.h"

#if (defined(_WIN32) && defined(_M_X64)) || (defined(__linux__) && defined(__x86_64__))
#define X64_HANDLER 1
#else
#define X64_HANDLER 0
#endif

#if (defined(__APPLE__) && defined(__aarch64__)) || X64_HANDLER

#define SEGMENT_SIZE 0x10000
#define MAX_LOGGED 128

#define SEGMENT_START "\0\0\0\0Borland C++ - Copyright 1991 Borland Intl."

/* Padded, so a wide read that starts near the end stays inside, and aligned for the widest vector
 * move, which faults on an address that is not a multiple of its size. */
static _Alignas(64) uint8_t segment[SEGMENT_SIZE + 64] = SEGMENT_START;
/* Each logged access: where it happened and who called that, so a second path is logged too. */
static uintptr_t logged[MAX_LOGGED][2];
static MTY_Atomic32 logged_count;

#define CALLERS 6

static bool first_logging(uintptr_t pc, uintptr_t caller)
{
	int count = MTY_Atomic32Get(&logged_count), slot;

	for (int i = 0; i < count && i < MAX_LOGGED; i++) {
		if (logged[i][0] == pc && logged[i][1] == caller)
			return false;
	}
	/* With the table full, repeats can't be told from new places, so nothing more is logged. */
	if (count >= MAX_LOGGED || (slot = MTY_Atomic32Add(&logged_count, 1) - 1) >= MAX_LOGGED)
		return false;
	logged[slot][0] = pc;
	logged[slot][1] = caller;
	return true;
}

#ifndef _WIN32
#include <dlfcn.h>

char *__cxa_demangle(const char *name, char *buffer, size_t *length, int *status);

/* A code address as "function+offset", or "module+offset" when the name isn't visible. */
static void describe(uintptr_t pc, char *out, size_t size)
{
	Dl_info info;

	if (dladdr((void *) pc, &info) && info.dli_sname != NULL) {
		char *name = __cxa_demangle(info.dli_sname, NULL, NULL, NULL);

		snprintf(out, size, "%s+%lu", name != NULL ? name : info.dli_sname,
			(unsigned long) (pc - (uintptr_t) info.dli_saddr));
		free(name);
	} else if (dladdr((void *) pc, &info) && info.dli_fname != NULL) {
		snprintf(out, size, "%s+%#lx", strrchr(info.dli_fname, '/') ? strrchr(info.dli_fname, '/') + 1
			: info.dli_fname, (unsigned long) (pc - (uintptr_t) info.dli_fbase));
	} else {
		snprintf(out, size, "%#lx", (unsigned long) pc);
	}
}

void print_access(const char *what, uintptr_t pc, uintptr_t address, const uintptr_t *callers,
	int count)
{
	char text[512];

	describe(pc, text, sizeof text);
	fprintf(stderr, "%s at %s (address %#lx)\n", what, text, (unsigned long) address);
	for (int i = 0; i < count; i++) {
		describe(callers[i], text, sizeof text);
		fprintf(stderr, "  called from %s\n", text);
	}
}
#endif

/* The game can write through a null pointer too; each program starts with a clean segment. */
void nullpage_reset(void)
{
	memset(segment, 0, sizeof segment);
	memcpy(segment, SEGMENT_START, sizeof SEGMENT_START);
}

static void access_segment(uint64_t address, uint8_t *bytes, unsigned n, bool store)
{
	for (unsigned i = 0; i < n; i++) {
		uint64_t a = address + i;

		if (a >= SEGMENT_SIZE) {
			if (!store)
				bytes[i] = 0;
		} else if (store) {
			segment[a] = bytes[i];
		} else {
			bytes[i] = segment[a];
		}
	}
}

static uint64_t read_value(const uint8_t *bytes, unsigned n)
{
	uint64_t v = 0;

	for (unsigned i = 0; i < n && i < 8; i++)
		v |= (uint64_t) bytes[i] << (8 * i);
	return v;
}

static uint64_t sign_extend(uint64_t v, unsigned bits)
{
	uint64_t m = 1ull << (bits - 1);

	return (v ^ m) - m;
}

#else

void nullpage_reset(void)
{
}

#endif

#if defined(__APPLE__) && defined(__aarch64__)

#include <mach/thread_status.h>
#include <sys/ucontext.h>

typedef struct __darwin_arm_thread_state64 cpu_state;
typedef struct __darwin_arm_neon_state64 simd_state;

static uint64_t get_x(cpu_state *ss, unsigned n, bool sp)
{
	if (n == 31)
		return sp ? (uint64_t) arm_thread_state64_get_sp(*ss) : 0;
	if (n == 29)
		return (uint64_t) arm_thread_state64_get_fp(*ss);
	if (n == 30)
		return (uint64_t) arm_thread_state64_get_lr(*ss);
	return ss->__x[n];
}

static void set_x(cpu_state *ss, unsigned n, uint64_t value, bool sp)
{
	if (n == 31) {
		if (sp)
			arm_thread_state64_set_sp(*ss, value);
	} else if (n == 29) {
		arm_thread_state64_set_fp(*ss, value);
	} else if (n == 30) {
		arm_thread_state64_set_lr_fptr(*ss, (void *) value);
	} else {
		ss->__x[n] = value;
	}
}

/* One register's worth: a general register (bytes 1-8, loads optionally signed into 32 or 64
 * bits) or a SIMD register (bytes 1-16). */
static void transfer(cpu_state *ss, simd_state *ns, bool simd, unsigned rt, uint64_t address,
	unsigned bytes, bool load, int sign_into)
{
	uint8_t buffer[16] = {0};

	if (load) {
		access_segment(address, buffer, bytes, false);
		if (simd) {
			__uint128_t v = 0;
			memcpy(&v, buffer, bytes);
			ns->__v[rt] = v;
		} else {
			uint64_t v = read_value(buffer, bytes);
			if (sign_into)
				v = sign_extend(v, bytes * 8);
			if (sign_into == 32 || (!sign_into && bytes < 8))
				v &= 0xffffffffu;
			set_x(ss, rt, v, false);
		}
	} else {
		if (simd) {
			memcpy(buffer, &ns->__v[rt], bytes);
		} else {
			uint64_t v = get_x(ss, rt, false);
			memcpy(buffer, &v, bytes);
		}
		access_segment(address, buffer, bytes, true);
	}
}

static uint64_t extend_register(uint64_t v, unsigned option)
{
	switch (option) {
	case 2: return (uint32_t) v;                          /* UXTW */
	case 6: return (uint64_t) (int64_t) (int32_t) v;      /* SXTW */
	default: return v;                                     /* LSL, SXTX */
	}
}

/* Performs one A64 load or store against the stand-in segment. False when not understood. */
static bool emulate(cpu_state *ss, simd_state *ns, uint32_t insn)
{
	unsigned rt = insn & 31, rn = (insn >> 5) & 31;

	if ((insn & 0xffffffe0) == 0xd50b7420) {
		/* DC ZVA, which memset uses: clears the 64-byte block holding the address. */
		uint8_t zeros[64] = {0};

		access_segment(get_x(ss, rt, false) & ~UINT64_C(63), zeros, sizeof zeros, true);
		return true;
	}

	if ((insn & 0x3a000000) == 0x28000000) {
		/* Load/store pair. */
		unsigned opc = insn >> 30, type = (insn >> 23) & 3;
		bool simd = (insn >> 26) & 1, load = (insn >> 22) & 1;
		unsigned rt2 = (insn >> 10) & 31, bytes;
		int sign_into = 0;
		int64_t offset = sign_extend((insn >> 15) & 0x7f, 7);
		uint64_t base = get_x(ss, rn, true), address;

		if (simd)
			bytes = opc == 0 ? 4 : opc == 1 ? 8 : 16;
		else if (opc == 1)
			bytes = 4, sign_into = 64;
		else
			bytes = opc == 0 ? 4 : 8;
		offset *= (int64_t) bytes;
		address = type == 1 ? base : base + (uint64_t) offset;
		transfer(ss, ns, simd, rt, address, bytes, load, sign_into);
		transfer(ss, ns, simd, rt2, address + bytes, bytes, load, sign_into);
		if (type == 1 || type == 3)
			set_x(ss, rn, base + (uint64_t) offset, true);
		return true;
	}

	if ((insn & 0x3a000000) == 0x38000000) {
		/* Load/store one register. */
		unsigned size = insn >> 30, opc = (insn >> 22) & 3;
		bool simd = (insn >> 26) & 1, load, unsigned_offset = (insn >> 24) & 1;
		unsigned bytes, scale;
		int sign_into = 0;
		uint64_t base = get_x(ss, rn, true), address;
		bool writeback = false;
		int64_t imm = 0;

		if (simd) {
			scale = (opc & 2) && size == 0 ? 4 : size;
			bytes = 1u << scale;
			load = opc & 1;
		} else {
			scale = size;
			bytes = 1u << size;
			load = opc != 0;
			if (opc == 2 && size == 3)
				return true;                                       /* PRFM */
			if (opc == 2)
				sign_into = 64;
			else if (opc == 3)
				sign_into = 32;
		}

		if (unsigned_offset) {
			address = base + ((uint64_t) ((insn >> 10) & 0xfff) << scale);
		} else if ((insn >> 21) & 1) {
			if (((insn >> 10) & 3) != 2)
				return false;
			unsigned rm = (insn >> 16) & 31, option = (insn >> 13) & 7;
			bool shift = (insn >> 12) & 1;
			address = base + (extend_register(get_x(ss, rm, false), option) << (shift ? scale : 0));
		} else {
			unsigned mode = (insn >> 10) & 3;
			imm = sign_extend((insn >> 12) & 0x1ff, 9);
			address = mode == 1 ? base : base + (uint64_t) imm;
			writeback = mode == 1 || mode == 3;
		}
		transfer(ss, ns, simd, rt, address, bytes, load, sign_into);
		if (writeback)
			set_x(ss, rn, base + (uint64_t) imm, true);
		return true;
	}
	return false;
}

/* The callers, from the fault's own registers: lr, then the frame records x29 links. The arm64
 * ABI keeps frame pointers, so this works in optimised builds too. */
static int find_callers(const cpu_state *ss, uintptr_t pc, uintptr_t *callers)
{
	Dl_info here, info;
	uintptr_t sp = (uintptr_t) arm_thread_state64_get_sp(*ss);
	uintptr_t fp = (uintptr_t) arm_thread_state64_get_fp(*ss);
	uintptr_t lr = (uintptr_t) arm_thread_state64_get_lr(*ss);
	int n = 0;

	/* lr points back into the faulting function itself once that has made a call. */
	if (!dladdr((void *) pc, &here) || !dladdr((void *) lr, &info) || info.dli_saddr != here.dli_saddr)
		callers[n++] = lr;
	while (n < CALLERS && fp >= sp && fp < sp + 0x800000 && (fp & 15) == 0) {
		uintptr_t next = ((uintptr_t *) fp)[0], ret = ((uintptr_t *) fp)[1];

		if (ret == 0)
			break;
		if (n == 0 || callers[n - 1] != ret)
			callers[n++] = ret;
		if (next <= fp)
			break;
		fp = next;
	}
	return n;
}

static void log_once(const cpu_state *ss, uintptr_t pc, uintptr_t address)
{
	uintptr_t callers[CALLERS];
	int count = find_callers(ss, pc, callers);

	if (first_logging(pc, count > 0 ? callers[0] : 0))
		print_access("null access", pc, address, callers, count);
}

static void on_fault(int sig, siginfo_t *info, void *context)
{
	ucontext_t *uc = context;
	uintptr_t address = (uintptr_t) info->si_addr;
	cpu_state *ss = &uc->uc_mcontext->__ss;
	uintptr_t pc = (uintptr_t) arm_thread_state64_get_pc(*ss);

	if (address < SEGMENT_SIZE && emulate(ss, &uc->uc_mcontext->__ns, *(const uint32_t *) pc)) {
		log_once(ss, pc, address);
		arm_thread_state64_set_pc_fptr(*ss, (void *) (pc + 4));
		return;
	}
	/* Anything else is a real crash: let it happen as usual. */
#ifdef U7_ARENA_CHECK
	uintptr_t callers[CALLERS];
	arena_check_crash(sig, pc, address, callers, find_callers(ss, pc, callers));
#endif
	signal(sig, SIG_DFL);
}

void nullpage_install(void)
{
	struct sigaction sa;

	memset(&sa, 0, sizeof sa);
	sa.sa_sigaction = on_fault;
	sa.sa_flags = SA_SIGINFO;
	sigemptyset(&sa.sa_mask);
	sigaction(SIGSEGV, &sa, NULL);
	sigaction(SIGBUS, &sa, NULL);
}

#elif X64_HANDLER

#ifdef _WIN32
#include <windows.h>
#include <dbghelp.h>

typedef CONTEXT cpu_context;
#else
#include <dlfcn.h>
#include <ucontext.h>

typedef mcontext_t cpu_context;
#endif

#define NO_REG (-1)
#define TRAP_FLAG 0x100

/* What the handler needs to know about one x64 instruction. Registers are numbered as the
 * encoding numbers them: rax, rcx, rdx, rbx, rsp, rbp, rsi, rdi, r8 to r15. */
typedef struct {
	int base, index, scale;
	bool string;          /* movs, cmps, stos, lods, scas: addresses in rsi and rdi */
	bool addr32;          /* 0x67 address-size override */
	bool vex;             /* VEX/EVEX prefix */
	bool rep;             /* 0xf2/0xf3 prefix */
	bool size16;          /* 0x66 operand-size override */
	unsigned rex;
	unsigned map, op, regf;
	int imm_offset;       /* bytes from pc to immediate, or end of instruction if none */
	int reg;              /* the ModRM reg operand when it is a general register */
	bool pure_load;       /* reg is only written, with the loaded value */
	int size;             /* reg's size in bytes */
	bool high_byte;       /* reg is ah, ch, dh or bh */
	bool writes_rax_rdx;  /* mul, div, cmpxchg */
} insn_info;

/* The instruction being stepped on this thread, with the registers to put back after. */
static _Thread_local struct {
	bool armed;
	int count;
	int regs[2];
	uint64_t original[2];
	insn_info info;
} pending;

static bool one_byte_has_modrm(unsigned op)
{
	if (op < 0x40)
		return (op & 7) < 4;
	return op == 0x63 || op == 0x69 || op == 0x6b || (op >= 0x80 && op <= 0x8f) ||
		op == 0xc0 || op == 0xc1 || op == 0xc6 || op == 0xc7 || (op >= 0xd0 && op <= 0xd3) ||
		(op >= 0xd8 && op <= 0xdf) || op == 0xf6 || op == 0xf7 || op == 0xfe || op == 0xff;
}

static bool two_byte_has_modrm(unsigned op)
{
	return !((op >= 0x05 && op <= 0x09) || op == 0x0b || op == 0x0e || (op >= 0x30 && op <= 0x37) ||
		op == 0x77 || (op >= 0x80 && op <= 0x8f) || (op >= 0xa0 && op <= 0xa2) ||
		(op >= 0xa8 && op <= 0xaa) || (op >= 0xc8 && op <= 0xcf));
}

/* Finds the memory operand of the instruction at p. False when it is not understood. */
static bool decode(const uint8_t *start, insn_info *in)
{
	const uint8_t *p = start;
	bool size16 = false, vex = false;
	unsigned rex = 0, map, op, modrm, mod, rm, regf, sib = 0;
	int disp_bytes = 0;

	memset(in, 0, sizeof *in);
	in->base = in->index = in->reg = NO_REG;
	in->scale = 1;
	for (;; p++) {
		if (*p == 0x66)
			size16 = true;
		else if (*p == 0x67)
			in->addr32 = true;
		else if (*p == 0x64 || *p == 0x65)
			return false;                      /* fs, gs */
		else if (*p == 0xf2 || *p == 0xf3)
			in->rep = true;
		else if (*p != 0xf0 && *p != 0x26 && *p != 0x2e && *p != 0x36 && *p != 0x3e)
			break;
	}
	if ((*p & 0xf0) == 0x40)
		rex = *p++;                                /* 0100WRXB */
	if (*p == 0xc5) {
		rex = (p[1] & 0x80) ? 0 : 4;
		map = 1, op = p[2], p += 3, vex = true;
	} else if (*p == 0xc4) {
		rex = ((~p[1] >> 5) & 7) | ((p[2] & 0x80) ? 8 : 0);
		map = p[1] & 0x1f, op = p[3], p += 4, vex = true;
		if (map < 1 || map > 3)
			return false;
	} else if (*p == 0x62) {
		/* EVEX (AVX-512, as in glibc's string functions): R, X, B inverted as in VEX. The
		 * displacement is scaled, but only the registers matter here. */
		rex = ((~p[1] >> 5) & 7) | ((p[2] & 0x80) ? 8 : 0);
		map = p[1] & 7, op = p[4], p += 5, vex = true;
		if (map == 0 || map == 4)
			return false;
	} else if (*p == 0x0f) {
		if (p[1] == 0x38 || p[1] == 0x3a)
			map = p[1] == 0x38 ? 2 : 3, op = p[2], p += 3;
		else
			map = 1, op = p[1], p += 2;
	} else {
		map = 0, op = *p++;
	}

	in->vex = vex;
	in->size16 = size16;
	in->rex = rex;
	in->map = map;
	in->op = op;

	if (map == 0 && ((op >= 0xa4 && op <= 0xa7) || (op >= 0xaa && op <= 0xaf))) {
		in->string = true;
		in->imm_offset = (int) (p - start);
		return !in->addr32;
	}
	if (!vex && ((map == 0 && !one_byte_has_modrm(op)) || (map == 1 && !two_byte_has_modrm(op))))
		return false;

	modrm = *p++;
	mod = modrm >> 6, rm = modrm & 7;
	regf = ((modrm >> 3) & 7) | ((rex & 4) ? 8 : 0);
	in->regf = regf;
	if (mod == 3)
		return false;
	if (rm == 4) {
		unsigned index;

		sib = *p++;
		index = ((sib >> 3) & 7) | ((rex & 2) ? 8 : 0);
		in->scale = 1 << (sib >> 6);
		if (index != 4)
			in->index = (int) index;
		if (!((sib & 7) == 5 && mod == 0))
			in->base = (int) ((sib & 7) | ((rex & 1) ? 8 : 0));
	} else if (rm == 5 && mod == 0) {
		return false;                              /* rip-relative */
	} else {
		in->base = (int) (rm | ((rex & 1) ? 8 : 0));
	}
	if (mod == 0 && rm == 4 && (sib & 7) == 5)
		disp_bytes = 4;
	else if (mod == 1)
		disp_bytes = 1;
	else if (mod == 2)
		disp_bytes = 4;
	in->imm_offset = (int) (p - start) + disp_bytes;

	/* Where the reg field names a general register, note it: it may be the one moved. */
	in->size = (rex & 8) ? 8 : size16 ? 2 : 4;
	if (vex) {
		if (map == 2 && op >= 0xf0)
			in->reg = (int) regf;                  /* BMI */
	} else if (map == 0) {
		if (op < 0x40 || op == 0x63 || op == 0x69 || op == 0x6b || (op >= 0x84 && op <= 0x8b)) {
			in->reg = (int) regf;
			in->pure_load = op == 0x8a || op == 0x8b || op == 0x63 || op == 0x69 || op == 0x6b;
			if (op < 0x40 ? !(op & 1) : (op == 0x84 || op == 0x86 || op == 0x88 || op == 0x8a))
				in->size = 1;
		} else if ((op == 0xf6 || op == 0xf7) && (regf & 7) >= 4) {
			in->writes_rax_rdx = true;
		}
	} else if (map == 1) {
		if ((op >= 0x40 && op <= 0x4f) || op == 0xa3 || op == 0xa4 || op == 0xa5 || op == 0xab ||
			op == 0xac || op == 0xad || op == 0xaf || (op >= 0xb0 && op <= 0xb3) ||
			(op >= 0xb6 && op <= 0xc1 && op != 0xb9 && op != 0xba)) {
			in->reg = (int) regf;
			in->pure_load = op == 0xb6 || op == 0xb7 || op == 0xbe || op == 0xbf;
			if (op == 0xb0 || op == 0xc0)
				in->size = 1;
			in->writes_rax_rdx = op == 0xb0 || op == 0xb1;
		}
	} else if (map == 2 && (op == 0xf0 || op == 0xf1)) {
		in->reg = (int) regf;                      /* movbe, crc32 */
	}
	if (in->size == 1 && in->reg >= 4 && in->reg < 8 && !rex) {
		in->reg -= 4;
		in->high_byte = true;
	}
	return true;
}

/* ---- Registers, in the encoding's numbering ---- */

#ifdef _WIN32
static uint64_t *gpr(cpu_context *c, int n)
{
	return (uint64_t *) &c->Rax + n;
}

static void set_rip(cpu_context *c, uintptr_t rip)
{
	c->Rip = (DWORD64) rip;
}

static uint32_t get_flags(const cpu_context *c)
{
	return (uint32_t) c->EFlags;
}

static void set_flags(cpu_context *c, uint32_t flags)
{
	c->EFlags = (DWORD) flags;
}

static void set_trap(cpu_context *c, bool on)
{
	if (on)
		c->EFlags |= TRAP_FLAG;
	else
		c->EFlags &= ~(DWORD) TRAP_FLAG;
}
#else
static const int greg_index[16] = {
	REG_RAX, REG_RCX, REG_RDX, REG_RBX, REG_RSP, REG_RBP, REG_RSI, REG_RDI,
	REG_R8, REG_R9, REG_R10, REG_R11, REG_R12, REG_R13, REG_R14, REG_R15,
};

static uint64_t *gpr(cpu_context *c, int n)
{
	return (uint64_t *) &c->gregs[greg_index[n]];
}

static void set_rip(cpu_context *c, uintptr_t rip)
{
	c->gregs[REG_RIP] = (greg_t) rip;
}

static uint32_t get_flags(const cpu_context *c)
{
	return (uint32_t) c->gregs[REG_EFL];
}

static void set_flags(cpu_context *c, uint32_t flags)
{
	c->gregs[REG_EFL] = (greg_t) flags;
}

static void set_trap(cpu_context *c, bool on)
{
	if (on)
		c->gregs[REG_EFL] |= TRAP_FLAG;
	else
		c->gregs[REG_EFL] &= ~(greg_t) TRAP_FLAG;
}
#endif

static void log_once(const cpu_context *c, uintptr_t pc, uintptr_t address, const char *what);

/* ---- Fallback x64 emulator for instructions that cannot be stepped by shifting a register ---- */

#define X64_CF 0x001u
#define X64_PF 0x004u
#define X64_AF 0x010u
#define X64_ZF 0x040u
#define X64_SF 0x080u
#define X64_OF 0x800u
#define X64_ARITH_FLAGS (X64_CF | X64_PF | X64_AF | X64_ZF | X64_SF | X64_OF)

static uint64_t size_mask(int size)
{
	return size == 8 ? ~UINT64_C(0) : (UINT64_C(1) << (size * 8)) - 1;
}

static uint64_t mem_read(uintptr_t address, int size)
{
	uint8_t buffer[8] = {0};

	access_segment(address, buffer, (unsigned) size, false);
	return read_value(buffer, (unsigned) size);
}

static void mem_write(uintptr_t address, uint64_t value, int size)
{
	uint8_t buffer[8];

	for (int i = 0; i < size; i++)
		buffer[i] = (uint8_t) (value >> (8 * i));
	access_segment(address, buffer, (unsigned) size, true);
}

static uint64_t read_reg(cpu_context *c, int reg, int size, bool high_byte)
{
	uint64_t v = *gpr(c, reg);

	if (size == 1)
		return high_byte ? (v >> 8) & 0xff : v & 0xff;
	return v & size_mask(size);
}

static void write_reg(cpu_context *c, int reg, uint64_t value, int size, bool high_byte)
{
	uint64_t *slot = gpr(c, reg);

	if (size == 1) {
		if (high_byte)
			*slot = (*slot & ~UINT64_C(0xff00)) | ((value & 0xff) << 8);
		else
			*slot = (*slot & ~UINT64_C(0xff)) | (value & 0xff);
	} else if (size == 2) {
		*slot = (*slot & ~UINT64_C(0xffff)) | (value & 0xffff);
	} else if (size == 4) {
		*slot = (uint32_t) value;
	} else {
		*slot = value;
	}
}

static uint32_t szp_flags(uint64_t res, int size)
{
	uint64_t mask = size_mask(size), sign = UINT64_C(1) << (size * 8 - 1);
	uint8_t low = (uint8_t) res;
	uint32_t f = 0;

	res &= mask;
	if (res == 0)
		f |= X64_ZF;
	if (res & sign)
		f |= X64_SF;
	low ^= low >> 4;
	low ^= low >> 2;
	low ^= low >> 1;
	if (!(low & 1))
		f |= X64_PF;
	return f;
}

static void set_logic_flags(cpu_context *c, uint64_t res, int size)
{
	uint32_t f = (get_flags(c) & ~X64_ARITH_FLAGS) | szp_flags(res, size);

	set_flags(c, f);
}

static uint64_t alu_add(cpu_context *c, uint64_t a, uint64_t b, uint64_t cf_in, int size, bool keep_cf)
{
	uint64_t mask = size_mask(size), sign = UINT64_C(1) << (size * 8 - 1);
	uint64_t res = (a + b + cf_in) & mask;
	uint32_t old = get_flags(c);
	uint32_t f = (old & ~X64_ARITH_FLAGS) | szp_flags(res, size);

	a &= mask;
	b &= mask;
	if (keep_cf)
		f |= old & X64_CF;
	else if (res < a || (cf_in && res == a))
		f |= X64_CF;
	if (((~(a ^ b)) & (a ^ res)) & sign)
		f |= X64_OF;
	if ((a ^ b ^ res) & 0x10)
		f |= X64_AF;
	set_flags(c, f);
	return res;
}

static uint64_t alu_sub(cpu_context *c, uint64_t a, uint64_t b, uint64_t cf_in, int size, bool keep_cf)
{
	uint64_t mask = size_mask(size), sign = UINT64_C(1) << (size * 8 - 1);
	uint64_t res = (a - b - cf_in) & mask;
	uint32_t old = get_flags(c);
	uint32_t f = (old & ~X64_ARITH_FLAGS) | szp_flags(res, size);

	a &= mask;
	b &= mask;
	if (keep_cf)
		f |= old & X64_CF;
	else if (a < b || (cf_in && a == b))
		f |= X64_CF;
	if (((a ^ b) & (a ^ res)) & sign)
		f |= X64_OF;
	if ((a ^ b ^ res) & 0x10)
		f |= X64_AF;
	set_flags(c, f);
	return res;
}

static uint64_t run_alu(cpu_context *c, unsigned kind, uint64_t a, uint64_t b, int size)
{
	uint64_t cf = (get_flags(c) & X64_CF) ? 1 : 0;
	uint64_t res;

	switch (kind) {
	case 0: return alu_add(c, a, b, 0, size, false);
	case 1: res = (a | b) & size_mask(size); set_logic_flags(c, res, size); return res;
	case 2: return alu_add(c, a, b, cf, size, false);
	case 3: return alu_sub(c, a, b, cf, size, false);
	case 4: res = (a & b) & size_mask(size); set_logic_flags(c, res, size); return res;
	case 5: return alu_sub(c, a, b, 0, size, false);
	case 6: res = (a ^ b) & size_mask(size); set_logic_flags(c, res, size); return res;
	case 7: return alu_sub(c, a, b, 0, size, false);
	}
	return a;
}

static uint64_t run_imul(cpu_context *c, uint64_t a, uint64_t b, int size)
{
	int64_t sa = (int64_t) sign_extend(a, (unsigned) (size * 8));
	int64_t sb = (int64_t) sign_extend(b, (unsigned) (size * 8));
	uint64_t res = (uint64_t) sa * (uint64_t) sb;
	bool overflow;

	if (size == 8) {
		if (sa == 0 || sb == 0)
			overflow = false;
		else if ((sa == INT64_MIN && sb == -1) || (sb == INT64_MIN && sa == -1))
			overflow = true;
		else
			overflow = (int64_t) res / sa != sb;
	} else {
		int64_t wide = sa * sb;
		overflow = wide != (int64_t) sign_extend((uint64_t) wide, (unsigned) (size * 8));
	}
	uint32_t f = get_flags(c) & ~(X64_CF | X64_OF);

	if (overflow)
		f |= X64_CF | X64_OF;
	set_flags(c, f);
	return res & size_mask(size);
}

static bool eval_cc(uint32_t f, unsigned cc)
{
	bool cf = (f & X64_CF) != 0, pf = (f & X64_PF) != 0, zf = (f & X64_ZF) != 0;
	bool sf = (f & X64_SF) != 0, of = (f & X64_OF) != 0;
	bool cond = false;

	switch (cc >> 1) {
	case 0: cond = of; break;
	case 1: cond = cf; break;
	case 2: cond = zf; break;
	case 3: cond = cf || zf; break;
	case 4: cond = sf; break;
	case 5: cond = pf; break;
	case 6: cond = sf != of; break;
	case 7: cond = zf || sf != of; break;
	}
	return (cc & 1) ? !cond : cond;
}

/* Emulates one x64 memory instruction against segment[] when register-shifting cannot handle it
 * (scaled index with no base, pure disp32, 0x67, base == index, or operand/address aliasing). */
static bool emulate_x64(cpu_context *c, uintptr_t pc, uintptr_t address, const insn_info *in)
{
	const uint8_t *imm_p = (const uint8_t *) pc + in->imm_offset;
	int op_size = (in->rex & 8) ? 8 : in->size16 ? 2 : 4;
	int imm_bytes = 0;

	if (in->string || in->vex || in->rep)
		return false;

	if (in->map == 0) {
		unsigned op = in->op;

		if (op < 0x40 && (op & 7) < 4) {
			unsigned kind = (op >> 3) & 7;
			int sz = (op & 1) ? op_size : 1;
			bool to_reg = (op & 2) != 0;

			log_once(c, pc, address, "null access");
			if (to_reg) {
				uint64_t a = read_reg(c, in->reg, sz, in->high_byte);
				uint64_t b = mem_read(address, sz);
				uint64_t res = run_alu(c, kind, a, b, sz);

				if (kind != 7)
					write_reg(c, in->reg, res, sz, in->high_byte);
			} else {
				uint64_t a = mem_read(address, sz);
				uint64_t b = read_reg(c, in->reg, sz, in->high_byte);
				uint64_t res = run_alu(c, kind, a, b, sz);

				if (kind != 7)
					mem_write(address, res, sz);
			}
			set_rip(c, pc + (uintptr_t) in->imm_offset);
			return true;
		}
		if (op == 0x8a || op == 0x8b) {
			int sz = op == 0x8a ? 1 : op_size;

			log_once(c, pc, address, "null access");
			write_reg(c, in->reg, mem_read(address, sz), sz, in->high_byte);
			set_rip(c, pc + (uintptr_t) in->imm_offset);
			return true;
		}
		if (op == 0x88 || op == 0x89) {
			int sz = op == 0x88 ? 1 : op_size;

			log_once(c, pc, address, "null access");
			mem_write(address, read_reg(c, in->reg, sz, in->high_byte), sz);
			set_rip(c, pc + (uintptr_t) in->imm_offset);
			return true;
		}
		if (op == 0x63) {
			uint64_t val = mem_read(address, 4);

			log_once(c, pc, address, "null access");
			if (op_size == 8)
				val = sign_extend(val, 32);
			write_reg(c, in->reg, val, op_size, false);
			set_rip(c, pc + (uintptr_t) in->imm_offset);
			return true;
		}
		if (op == 0x84 || op == 0x85) {
			int sz = op == 0x84 ? 1 : op_size;

			log_once(c, pc, address, "null access");
			set_logic_flags(c, mem_read(address, sz) & read_reg(c, in->reg, sz, in->high_byte), sz);
			set_rip(c, pc + (uintptr_t) in->imm_offset);
			return true;
		}
		if (op == 0x86 || op == 0x87) {
			int sz = op == 0x86 ? 1 : op_size;
			uint64_t m, r;

			log_once(c, pc, address, "null access");
			m = mem_read(address, sz);
			r = read_reg(c, in->reg, sz, in->high_byte);
			mem_write(address, r, sz);
			write_reg(c, in->reg, m, sz, in->high_byte);
			set_rip(c, pc + (uintptr_t) in->imm_offset);
			return true;
		}
		if (op == 0x69 || op == 0x6b) {
			uint64_t imm;

			imm_bytes = op == 0x6b ? 1 : (in->size16 ? 2 : 4);
			imm = sign_extend(read_value(imm_p, (unsigned) imm_bytes), (unsigned) (imm_bytes * 8));
			log_once(c, pc, address, "null access");
			write_reg(c, in->reg, run_imul(c, mem_read(address, op_size), imm, op_size), op_size, false);
			set_rip(c, pc + (uintptr_t) (in->imm_offset + imm_bytes));
			return true;
		}
		if (op == 0x80 || op == 0x81 || op == 0x83) {
			unsigned kind = in->regf & 7;
			int sz = op == 0x80 ? 1 : op_size;
			uint64_t imm, res;

			imm_bytes = (op == 0x80 || op == 0x83) ? 1 : (in->size16 ? 2 : 4);
			imm = read_value(imm_p, (unsigned) imm_bytes);
			if (op == 0x83 || (op == 0x81 && op_size == 8))
				imm = sign_extend(imm, (unsigned) (imm_bytes * 8));
			log_once(c, pc, address, "null access");
			res = run_alu(c, kind, mem_read(address, sz), imm, sz);
			if (kind != 7)
				mem_write(address, res, sz);
			set_rip(c, pc + (uintptr_t) (in->imm_offset + imm_bytes));
			return true;
		}
		if ((op == 0xc6 || op == 0xc7) && (in->regf & 7) == 0) {
			int sz = op == 0xc6 ? 1 : op_size;
			uint64_t imm;

			imm_bytes = op == 0xc6 ? 1 : (in->size16 ? 2 : 4);
			imm = read_value(imm_p, (unsigned) imm_bytes);
			if (op == 0xc7 && op_size == 8)
				imm = sign_extend(imm, 32);
			log_once(c, pc, address, "null access");
			mem_write(address, imm, sz);
			set_rip(c, pc + (uintptr_t) (in->imm_offset + imm_bytes));
			return true;
		}
		if ((op == 0xf6 || op == 0xf7) && (in->regf & 7) <= 1) {
			int sz = op == 0xf6 ? 1 : op_size;
			uint64_t imm;

			imm_bytes = op == 0xf6 ? 1 : (in->size16 ? 2 : 4);
			imm = read_value(imm_p, (unsigned) imm_bytes);
			if (op == 0xf7 && op_size == 8)
				imm = sign_extend(imm, 32);
			log_once(c, pc, address, "null access");
			set_logic_flags(c, mem_read(address, sz) & imm, sz);
			set_rip(c, pc + (uintptr_t) (in->imm_offset + imm_bytes));
			return true;
		}
		if ((op == 0xfe || op == 0xff) && (in->regf & 7) <= 1) {
			int sz = op == 0xfe ? 1 : op_size;
			uint64_t m, res;

			log_once(c, pc, address, "null access");
			m = mem_read(address, sz);
			res = (in->regf & 7) == 0 ? alu_add(c, m, 1, 0, sz, true) : alu_sub(c, m, 1, 0, sz, true);
			mem_write(address, res, sz);
			set_rip(c, pc + (uintptr_t) in->imm_offset);
			return true;
		}
	} else if (in->map == 1) {
		unsigned op = in->op;

		if (op == 0xb6 || op == 0xb7 || op == 0xbe || op == 0xbf) {
			int src_sz = (op & 1) ? 2 : 1;
			uint64_t val = mem_read(address, src_sz);

			if (op >= 0xbe)
				val = sign_extend(val, (unsigned) (src_sz * 8));
			log_once(c, pc, address, "null access");
			write_reg(c, (int) in->regf, val, op_size, false);
			set_rip(c, pc + (uintptr_t) in->imm_offset);
			return true;
		}
		if (op >= 0x40 && op <= 0x4f) {
			log_once(c, pc, address, "null access");
			if (eval_cc(get_flags(c), op & 0xf))
				write_reg(c, (int) in->regf, mem_read(address, op_size), op_size, false);
			else if (op_size == 4)
				*gpr(c, (int) in->regf) = (uint32_t) *gpr(c, (int) in->regf);
			set_rip(c, pc + (uintptr_t) in->imm_offset);
			return true;
		}
		if (op == 0xaf) {
			log_once(c, pc, address, "null access");
			write_reg(c, (int) in->regf, run_imul(c, read_reg(c, (int) in->regf, op_size, false),
				mem_read(address, op_size), op_size), op_size, false);
			set_rip(c, pc + (uintptr_t) in->imm_offset);
			return true;
		}
		if (op == 0xc0 || op == 0xc1) {
			int sz = op == 0xc0 ? 1 : op_size;
			uint64_t m, r, res;

			log_once(c, pc, address, "null access");
			m = mem_read(address, sz);
			r = read_reg(c, in->reg, sz, in->high_byte);
			res = alu_add(c, m, r, 0, sz, false);
			mem_write(address, res, sz);
			write_reg(c, in->reg, m, sz, in->high_byte);
			set_rip(c, pc + (uintptr_t) in->imm_offset);
			return true;
		}
		if (op == 0xb0 || op == 0xb1) {
			int sz = op == 0xb0 ? 1 : op_size;
			uint64_t acc, m;

			log_once(c, pc, address, "null access");
			acc = read_reg(c, 0, sz, false);
			m = mem_read(address, sz);
			alu_sub(c, acc, m, 0, sz, false);
			if (acc == m)
				mem_write(address, read_reg(c, in->reg, sz, in->high_byte), sz);
			else
				write_reg(c, 0, m, sz, false);
			set_rip(c, pc + (uintptr_t) in->imm_offset);
			return true;
		}
	}
	return false;
}

static void arm(cpu_context *c, int reg)
{
	pending.regs[pending.count] = reg;
	pending.original[pending.count] = *gpr(c, reg);
	pending.count++;
}

/* Whether the instruction also uses the moved register as a value, which would see the move. */
static bool uses_moved_value(const insn_info *in, int reg)
{
	if (in->string)
		return false;
	if (in->base == in->index)
		return true;
	if (in->reg == reg && !in->pure_load)
		return true;
	return in->writes_rax_rdx && (reg == 0 || reg == 2);
}

/* Points the faulting instruction at the segment and arms a single step, or emulates it when
 * register-shifting cannot handle the addressing or operand aliasing. False when neither can. */
static bool begin_step(cpu_context *c, uintptr_t pc, uintptr_t address)
{
	insn_info in;

	if (!decode((const uint8_t *) pc, &in)) {
		log_once(c, pc, address, "unhandled null access");
		return false;
	}
	pending.count = 0;
	if (!in.addr32) {
		if (in.string) {
			if (*gpr(c, 6) < SEGMENT_SIZE)
				arm(c, 6);
			if (*gpr(c, 7) < SEGMENT_SIZE)
				arm(c, 7);
		} else if (in.base != NO_REG && *gpr(c, in.base) < SEGMENT_SIZE) {
			arm(c, in.base);
		} else if (in.index != NO_REG && in.scale == 1 && *gpr(c, in.index) < SEGMENT_SIZE) {
			arm(c, in.index);
		}
		for (int i = 0; i < pending.count; i++) {
			if (uses_moved_value(&in, pending.regs[i]))
				pending.count = 0;
		}
	}
	if (pending.count == 0) {
		if (emulate_x64(c, pc, address, &in))
			return true;
		log_once(c, pc, address, "unhandled null access");
		return false;
	}

	/* Log before shifting registers so stack unwinding sees the real faulting context. */
	log_once(c, pc, address, "null access");
	for (int i = 0; i < pending.count; i++)
		*gpr(c, pending.regs[i]) += (uintptr_t) segment;
	pending.info = in;
	pending.armed = true;
	set_trap(c, true);
	return true;
}

/* After the one instruction: puts the moved registers back. */
static void finish_step(cpu_context *c)
{
	uintptr_t moved_by = (uintptr_t) segment;

	for (int i = 0; i < pending.count; i++) {
		int reg = pending.regs[i];
		uint64_t *value = gpr(c, reg), original = pending.original[i], mask = ~(uint64_t) 0;

		if (pending.info.string) {
			*value -= moved_by;                    /* keep how far it advanced */
			continue;
		}
		if (reg != pending.info.reg) {
			*value = original;
			continue;
		}
		/* A load into the moved register: keep what it loaded. Narrow loads keep the rest. */
		if (pending.info.size == 1)
			mask = pending.info.high_byte ? 0xff00 : 0xff;
		else if (pending.info.size == 2)
			mask = 0xffff;
		*value = (original & ~mask) | (*value & mask);
	}
	set_trap(c, false);
	pending.armed = false;
}

#ifdef _WIN32

static bool dbghelp_ready;
static volatile LONG log_lock;

/* A code address as "function+offset" from the debug symbols, or "module+offset". */
static void describe(uintptr_t pc, char *out, size_t size)
{
	char buffer[sizeof(SYMBOL_INFO) + 256];
	SYMBOL_INFO *symbol = (SYMBOL_INFO *) buffer;
	DWORD64 offset = 0;
	HMODULE module;
	char path[MAX_PATH];

	memset(buffer, 0, sizeof buffer);
	symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
	symbol->MaxNameLen = 255;
	if (dbghelp_ready && SymFromAddr(GetCurrentProcess(), pc, &offset, symbol))
		snprintf(out, size, "%s+%llu", symbol->Name, (unsigned long long) offset);
	else if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
		GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR) pc, &module) &&
		GetModuleFileNameA(module, path, sizeof path) != 0)
		snprintf(out, size, "%s+%#llx", strrchr(path, '\\') ? strrchr(path, '\\') + 1 : path,
			(unsigned long long) (pc - (uintptr_t) module));
	else
		snprintf(out, size, "%#llx", (unsigned long long) pc);
}

/* The callers, unwound from the fault's own context with the image's unwind tables. */
static int find_callers(const CONTEXT *c, uintptr_t *callers)
{
	CONTEXT ctx = *c;
	const NT_TIB *tib = (const NT_TIB *) NtCurrentTeb();
	DWORD64 stack_low = (DWORD64) (uintptr_t) tib->StackLimit;
	DWORD64 stack_high = (DWORD64) (uintptr_t) tib->StackBase;
	int n = 0;

	while (n < CALLERS) {
		DWORD64 image = 0, frame = 0;
		PVOID data = NULL;
		PRUNTIME_FUNCTION function = RtlLookupFunctionEntry(ctx.Rip, &image, NULL);

		if (function != NULL) {
			RtlVirtualUnwind(UNW_FLAG_NHANDLER, image, ctx.Rip, function, &ctx, &data, &frame, NULL);
		} else {
			/* A leaf: the return address is on top of the stack. */
			if ((ctx.Rsp & 7) != 0 || ctx.Rsp < stack_low || ctx.Rsp + 8 > stack_high)
				break;
			ctx.Rip = *(DWORD64 *) ctx.Rsp;
			ctx.Rsp += 8;
		}
		if (ctx.Rip == 0)
			break;
		callers[n++] = (uintptr_t) ctx.Rip;
	}
	return n;
}

static void log_once(const cpu_context *c, uintptr_t pc, uintptr_t address, const char *what)
{
	uintptr_t callers[CALLERS];
	int count;
	char text[512];

	/* Non-blocking lock so dbghelp cannot race across threads or deadlock inside a VEH. */
	if (InterlockedCompareExchange(&log_lock, 1, 0) != 0)
		return;
	count = find_callers(c, callers);
	if (first_logging(pc, count > 0 ? callers[0] : 0)) {
		describe(pc, text, sizeof text);
		fprintf(stderr, "%s at %s (address %#llx)\n", what, text, (unsigned long long) address);
		for (int i = 0; i < count; i++) {
			describe(callers[i], text, sizeof text);
			fprintf(stderr, "  called from %s\n", text);
		}
	}
	InterlockedExchange(&log_lock, 0);
}

static LONG CALLBACK on_exception(EXCEPTION_POINTERS *pointers)
{
	EXCEPTION_RECORD *record = pointers->ExceptionRecord;
	CONTEXT *c = pointers->ContextRecord;

	if (record->ExceptionCode == EXCEPTION_SINGLE_STEP && pending.armed) {
		finish_step(c);
		return EXCEPTION_CONTINUE_EXECUTION;
	}
	/* Only reads and writes below 64 KB; anything else is a real crash. */
	if (record->ExceptionCode != EXCEPTION_ACCESS_VIOLATION || record->NumberParameters < 2 ||
		record->ExceptionInformation[0] > 1 || record->ExceptionInformation[1] >= SEGMENT_SIZE ||
		pending.armed)
		return EXCEPTION_CONTINUE_SEARCH;
	if (!begin_step(c, (uintptr_t) c->Rip, (uintptr_t) record->ExceptionInformation[1]))
		return EXCEPTION_CONTINUE_SEARCH;
	return EXCEPTION_CONTINUE_EXECUTION;
}

void nullpage_install(void)
{
	SymSetOptions(SYMOPT_DEFERRED_LOADS | SYMOPT_UNDNAME);
	dbghelp_ready = SymInitialize(GetCurrentProcess(), NULL, TRUE);
	AddVectoredExceptionHandler(1, on_exception);
}

#else

#include <execinfo.h>

/* The callers: glibc unwinds through the signal frame with the unwind tables, so this works
 * without frame pointers. Frames up to and including the faulting one are dropped. */
static int find_callers(uintptr_t pc, uintptr_t *callers)
{
	void *frames[CALLERS + 8];
	int count = backtrace(frames, CALLERS + 8), first = 0, n = 0;
	Dl_info here, info;

	for (int i = 0; i < count; i++) {
		if ((uintptr_t) frames[i] == pc || (dladdr((void *) pc, &here) && dladdr(frames[i], &info) &&
			info.dli_saddr == here.dli_saddr && here.dli_saddr != NULL)) {
			first = i + 1;
			break;
		}
	}
	for (int i = first; i < count && n < CALLERS; i++)
		callers[n++] = (uintptr_t) frames[i];
	return n;
}

static void log_once(const cpu_context *c, uintptr_t pc, uintptr_t address, const char *what)
{
	uintptr_t callers[CALLERS];
	int count = find_callers(pc, callers);

	(void) c;
	if (first_logging(pc, count > 0 ? callers[0] : 0))
		print_access(what, pc, address, callers, count);
}

static void on_signal(int sig, siginfo_t *info, void *context)
{
	mcontext_t *c = &((ucontext_t *) context)->uc_mcontext;

	if (sig == SIGTRAP) {
		if (pending.armed) {
			finish_step(c);
			return;
		}
		/* Not ours: take the default action now. */
		signal(SIGTRAP, SIG_DFL);
		raise(SIGTRAP);
		return;
	}
	/* Only accesses below 64 KB; anything else is a real crash. Linux gives address 0 and SI_KERNEL
	 * for a wild pointer outside the address space. */
	if (info->si_code != SI_KERNEL && (uintptr_t) info->si_addr < SEGMENT_SIZE && !pending.armed &&
		begin_step(c, (uintptr_t) c->gregs[REG_RIP], (uintptr_t) info->si_addr))
		return;
#ifdef U7_ARENA_CHECK
	uintptr_t callers[CALLERS];
	arena_check_crash(sig, (uintptr_t) c->gregs[REG_RIP], (uintptr_t) info->si_addr, callers,
		find_callers((uintptr_t) c->gregs[REG_RIP], callers));
#endif
	signal(sig, SIG_DFL);
}

void nullpage_install(void)
{
	struct sigaction sa;

	memset(&sa, 0, sizeof sa);
	sa.sa_sigaction = on_signal;
	sa.sa_flags = SA_SIGINFO;
	sigemptyset(&sa.sa_mask);
	sigaction(SIGSEGV, &sa, NULL);
	sigaction(SIGBUS, &sa, NULL);
	sigaction(SIGTRAP, &sa, NULL);
}

#endif

#else

void nullpage_install(void)
{
}

#endif
