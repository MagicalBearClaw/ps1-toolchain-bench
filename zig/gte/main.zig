//! psyqo's GTE kernels in Zig: the inputs, kernels and output of
//! examples/psyqo-gte, whose expected.txt this test shares. Register
//! accesses follow psyqo's Safe/Unsafe rule: two nops after the last write
//! before a command, one after each read. Commands are the words psyqo's
//! gte-kernels.hh emits, written as cop2 words as psyqo writes them.
//! Register numbers and words go in as "i" operands, as in psyqo.

const std = @import("std");
const bench = @import("bench");
pub const panic = bench.panic;

// Inputs: examples/psyqo-gte/inputs.h.
const rt = [3][3]i16{ .{ 3547, 0, 2048 }, .{ -1024, 3859, 1773 }, .{ -1773, -1365, 3071 } };
const tr = [3]i32{ 100, -50, 1200 };
const ofx: i32 = 160 << 16;
const ofy: i32 = 120 << 16;
const h: u16 = 320;
const dqa: i16 = 0x100;
const dqb: i32 = 0x100000;
const zsf3: i16 = 0x555;
const zsf4: i16 = 0x400;
const v0 = [3]i16{ 200, -300, 400 };
const v1 = [3]i16{ -500, 250, -100 };
const v2 = [3]i16{ 50, 60, 70 };
const vsat = [3]i16{ 0x7fff, 0x7fff, 0x7fff };
const vclip = [3]i16{ 3000, 0, -2000 };
const passes = 16384;

// GTE registers: data registers for mtc2/mfc2, control registers for ctc2/cfc2.
const D = enum(u5) { VXY0 = 0, VZ0 = 1, VXY1 = 2, VZ1 = 3, VXY2 = 4, VZ2 = 5, OTZ = 7, IR0 = 8, IR1 = 9, IR2 = 10, IR3 = 11, SXY0 = 12, SXY1 = 13, SXY2 = 14, SZ0 = 16, SZ1 = 17, SZ2 = 18, SZ3 = 19, MAC0 = 24, MAC1 = 25, MAC2 = 26, MAC3 = 27 };
const C = enum(u5) { R11R12 = 0, R13R21 = 1, R22R23 = 2, R31R32 = 3, R33 = 4, TRX = 5, TRY = 6, TRZ = 7, OFX = 24, OFY = 25, H = 26, DQA = 27, DQB = 28, ZSF3 = 29, ZSF4 = 30, FLAG = 31 };

const Safety = enum { unsafe, safe };

inline fn pad(comptime safety: Safety) void {
    if (safety == .safe) asm volatile ("nop\nnop");
}

inline fn mtc2(comptime reg: D, comptime safety: Safety, value: u32) void {
    asm volatile ("mtc2 %[v], $%[r]"
        :
        : [v] "r" (value),
          [r] "i" (@as(u32, @intFromEnum(reg))),
    );
    pad(safety);
}

inline fn ctc2(comptime reg: C, comptime safety: Safety, value: u32) void {
    asm volatile ("ctc2 %[v], $%[r]"
        :
        : [v] "r" (value),
          [r] "i" (@as(u32, @intFromEnum(reg))),
    );
    pad(safety);
}

inline fn mfc2(comptime reg: D) u32 {
    return asm volatile ("mfc2 %[v], $%[r]\nnop"
        : [v] "=r" (-> u32),
        : [r] "i" (@as(u32, @intFromEnum(reg))),
    );
}

inline fn cfc2(comptime reg: C) u32 {
    return asm volatile ("cfc2 %[v], $%[r]\nnop"
        : [v] "=r" (-> u32),
        : [r] "i" (@as(u32, @intFromEnum(reg))),
    );
}

inline fn cop2(comptime word: u32) void {
    asm volatile ("cop2 %[w]"
        :
        : [w] "i" (word),
    );
}

// psyqo's command words (gte-kernels.hh).
const RTV0 = 0x486012; // mvmva<RT, V0, Zero>
const RTV0TR = 0x480012; // mvmva<RT, V0, TR>
const RT_V1_TR_LM = 0x488412; // mvmva<RT, V1, TR, Shifted, Limited>
const RTV2 = 0x496012; // mvmva<RT, V2, Zero>
const RTPS = 0x0180001;
const RTPT = 0x0280030;
const NCLIP = 0x1400006;
const AVSZ3 = 0x158002d;
const AVSZ4 = 0x168002e;

fn pack(lo: i16, hi: i16) u32 {
    return @as(u32, @as(u16, @bitCast(lo))) | @as(u32, @as(u16, @bitCast(hi))) << 16;
}

fn ext(v: anytype) u32 {
    return @bitCast(@as(i32, v));
}

inline fn vertex(comptime xy: D, comptime z: D, comptime last: Safety, v: [3]i16) void {
    mtc2(xy, .unsafe, pack(v[0], v[1]));
    mtc2(z, last, ext(v[2]));
}

fn setup() void {
    ctc2(.R11R12, .unsafe, pack(rt[0][0], rt[0][1]));
    ctc2(.R13R21, .unsafe, pack(rt[0][2], rt[1][0]));
    ctc2(.R22R23, .unsafe, pack(rt[1][1], rt[1][2]));
    ctc2(.R31R32, .unsafe, pack(rt[2][0], rt[2][1]));
    ctc2(.R33, .unsafe, ext(rt[2][2]));
    ctc2(.TRX, .unsafe, ext(tr[0]));
    ctc2(.TRY, .unsafe, ext(tr[1]));
    ctc2(.TRZ, .unsafe, ext(tr[2]));
    ctc2(.OFX, .unsafe, ext(ofx));
    ctc2(.OFY, .unsafe, ext(ofy));
    ctc2(.H, .unsafe, h);
    ctc2(.DQA, .unsafe, ext(dqa));
    ctc2(.DQB, .unsafe, ext(dqb));
    ctc2(.ZSF3, .unsafe, ext(zsf3));
    ctc2(.ZSF4, .safe, ext(zsf4));
}

/// A register to read after a kernel: a data register, or FLAG.
const Reg = union(enum) { d: D, flag };

const mvmva_regs = [_]Reg{ .{ .d = .MAC1 }, .{ .d = .MAC2 }, .{ .d = .MAC3 }, .{ .d = .IR1 }, .{ .d = .IR2 }, .{ .d = .IR3 }, .flag };
const rtps_regs = [_]Reg{ .{ .d = .SXY2 }, .{ .d = .SZ3 }, .{ .d = .IR0 }, .{ .d = .IR1 }, .{ .d = .IR2 }, .{ .d = .IR3 }, .{ .d = .MAC0 }, .flag };
const rtpt_regs = [_]Reg{ .{ .d = .SXY0 }, .{ .d = .SXY1 }, .{ .d = .SXY2 }, .{ .d = .SZ0 }, .{ .d = .SZ1 }, .{ .d = .SZ2 }, .{ .d = .SZ3 }, .{ .d = .IR0 }, .{ .d = .IR1 }, .{ .d = .IR2 }, .{ .d = .IR3 }, .{ .d = .MAC0 }, .flag };
const nclip_regs = [_]Reg{ .{ .d = .MAC0 }, .flag };
const avsz_regs = [_]Reg{ .{ .d = .MAC0 }, .{ .d = .OTZ }, .flag };

const Kernel = struct { name: []const u8, regs: []const Reg };
const kernels = [_]Kernel{
    .{ .name = "rotate", .regs = &mvmva_regs },
    .{ .name = "translate", .regs = &mvmva_regs },
    .{ .name = "rotate-lm", .regs = &mvmva_regs },
    .{ .name = "rotate-sat", .regs = &mvmva_regs },
    .{ .name = "project", .regs = &rtps_regs },
    .{ .name = "project-clip", .regs = &rtps_regs },
    .{ .name = "project3", .regs = &rtpt_regs },
    .{ .name = "nclip", .regs = &nclip_regs },
    .{ .name = "avsz3", .regs = &avsz_regs },
    .{ .name = "avsz4", .regs = &avsz_regs },
};

var results: [kernels.len][13]u32 = undefined;

inline fn save(comptime k: usize) void {
    inline for (kernels[k].regs, 0..) |reg, i| {
        results[k][i] = switch (reg) {
            .d => |d| mfc2(d),
            .flag => cfc2(.FLAG),
        };
    }
}

fn batch() void {
    vertex(.VXY0, .VZ0, .safe, v0);
    cop2(RTV0);
    save(0);

    vertex(.VXY0, .VZ0, .safe, v0);
    cop2(RTV0TR);
    save(1);

    vertex(.VXY1, .VZ1, .safe, v1);
    cop2(RT_V1_TR_LM);
    save(2);

    vertex(.VXY2, .VZ2, .safe, vsat);
    cop2(RTV2);
    save(3);

    vertex(.VXY0, .VZ0, .safe, v0);
    cop2(RTPS);
    save(4);

    vertex(.VXY0, .VZ0, .safe, vclip);
    cop2(RTPS);
    save(5);

    vertex(.VXY0, .VZ0, .unsafe, v0);
    vertex(.VXY1, .VZ1, .unsafe, v1);
    vertex(.VXY2, .VZ2, .safe, v2);
    cop2(RTPT);
    save(6);

    cop2(NCLIP);
    save(7);

    cop2(AVSZ3);
    save(8);

    cop2(AVSZ4);
    save(9);
}

export fn main() noreturn {
    setup();
    for (0..passes) |_| batch();
    for (kernels, 0..) |k, n| {
        for (k.regs, 0..) |reg, i| {
            const name = switch (reg) {
                .d => |d| @tagName(d),
                .flag => "FLAG",
            };
            bench.print("{s} {s} {x:0>8}\n", .{ k.name, name, results[n][i] });
        }
    }
    bench.exit(0);
}
