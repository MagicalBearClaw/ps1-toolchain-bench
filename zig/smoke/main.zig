//! Language smoke test. The compiler runs each operation at compile time, the
//! PS1 runs it on inputs the optimizer cannot see, and the results must be the
//! same bit for bit.

const std = @import("std");
const bench = @import("bench");
pub const panic = bench.panic;

var checks: u32 = 0;
var failures: u16 = 0;

fn same(a: anytype, b: @TypeOf(a)) bool {
    return switch (@typeInfo(@TypeOf(a))) {
        // Tells 0 from -0.
        .float => |f| @as(@Int(.unsigned, f.bits), @bitCast(a)) == @as(@Int(.unsigned, f.bits), @bitCast(b)),
        else => std.meta.eql(a, b),
    };
}

fn Args(comptime f: anytype) type {
    return std.meta.ArgsTuple(@TypeOf(f));
}

/// Check `f` with each element of `cases`, a tuple of argument tuples.
fn check(comptime name: []const u8, comptime f: anytype, comptime cases: anytype) void {
    const list = comptime list: {
        @setEvalBranchQuota(10_000);
        var array: [cases.len]Args(f) = undefined;
        for (&array, 0..) |*args, i| args.* = cases[i];
        break :list array;
    };
    checkList(name, f, &list);
}

fn checkList(comptime name: []const u8, comptime f: anytype, comptime cases: []const Args(f)) void {
    const Result = @typeInfo(@TypeOf(f)).@"fn".return_type.?;
    const expected = comptime results: {
        @setEvalBranchQuota(10_000_000);
        var results: [cases.len]Result = undefined;
        for (&results, cases) |*result, args| result.* = @call(.auto, f, args);
        break :results results;
    };
    for (cases, &expected, 0..) |args, result, i| {
        const found = @call(.never_inline, f, bench.hide(args));
        report(name, i, same(result, found));
    }
}

/// Every pair of `values` that `allowed` accepts.
fn pairs(comptime T: type, comptime values: []const T, comptime allowed: fn (T, T) bool) []const struct { T, T } {
    comptime {
        @setEvalBranchQuota(10_000);
        var list: []const struct { T, T } = &.{};
        for (values) |a| {
            for (values) |b| {
                if (allowed(a, b)) list = list ++ .{.{ a, b }};
            }
        }
        return list;
    }
}

fn report(name: []const u8, case: usize, ok: bool) void {
    checks += 1;
    if (ok) return;
    failures += 1;
    bench.print("FAIL {s}, case {d}\n", .{ name, case });
}

fn Integer(comptime T: type) type {
    const bits = @bitSizeOf(T);
    const Shift = std.math.Log2Int(T);
    return struct {
        const min = std.math.minInt(T);
        const max = std.math.maxInt(T);
        const values = [_]T{ 0, 1, 7, max / 3, max - 1, max, min, @truncate(0x5aa5f05a_3cc30f3c) };

        fn arithmetic(a: T, b: T) [5]T {
            return .{ a +% b, a -% b, a *% b, a +| b, a -| b };
        }
        fn overflow(a: T, b: T) [3]struct { T, u1 } {
            return .{ @addWithOverflow(a, b), @subWithOverflow(a, b), @mulWithOverflow(a, b) };
        }
        fn logic(a: T, b: T) [4]T {
            return .{ a & b, a | b, a ^ b, ~a };
        }
        fn compare(a: T, b: T) [4]bool {
            return .{ a < b, a <= b, a == b, @max(a, b) == a };
        }
        fn divide(a: T, b: T) [4]T {
            return .{ @divTrunc(a, b), @divFloor(a, b), @rem(a, b), @mod(a, b) };
        }
        fn shift(a: T, n: Shift) [2]T {
            return .{ a << n, a >> n };
        }
        fn count(a: T) [3]u8 {
            return .{ @clz(a), @ctz(a), @popCount(a) };
        }
        fn reverse(a: T) T {
            return @bitReverse(a);
        }
        fn widen(a: T) @Int(@typeInfo(T).int.signedness, 2 * bits) {
            return a;
        }

        fn any(_: T, _: T) bool {
            return true;
        }
        /// Division by zero and minInt / -1 are illegal.
        fn divisible(a: T, b: T) bool {
            return b != 0 and !(min < 0 and a == min and b == -1);
        }

        fn run() void {
            const name = @typeName(T);
            const all = comptime pairs(T, &values, any);
            check(name ++ " arithmetic", arithmetic, all);
            check(name ++ " overflow", overflow, all);
            check(name ++ " logic", logic, all);
            check(name ++ " compare", compare, all);
            check(name ++ " divide", divide, comptime pairs(T, &values, divisible));
            inline for (values) |a| {
                check(name ++ " shift", shift, .{ .{ a, 0 }, .{ a, 1 }, .{ a, bits / 2 }, .{ a, bits - 1 } });
                check(name ++ " count", count, .{.{a}});
                check(name ++ " reverse", reverse, .{.{a}});
                check(name ++ " widen", widen, .{.{a}});
            }
        }
    };
}

fn Float(comptime T: type) type {
    return struct {
        const tiny = std.math.floatTrueMin(T);
        const values = [_]T{ 0.0, -0.0, 1.0, -2.5, 0.1, 1e10, 3.3e-20, std.math.floatMin(T), tiny * 12345, -std.math.floatMax(T) };

        fn arithmetic(a: T, b: T) [3]T {
            return .{ a + b, a - b, a * b };
        }
        fn divide(a: T, b: T) T {
            return a / b;
        }
        fn compare(a: T, b: T) [4]bool {
            return .{ a < b, a <= b, a == b, a != b };
        }
        fn round(a: T) [6]T {
            return .{ @floor(a), @ceil(a), @trunc(a), @round(a), @abs(a), -a };
        }
        fn squareRoot(a: T) T {
            return @sqrt(a);
        }
        fn mulAdd(a: T, b: T, c: T) T {
            return @mulAdd(T, a, b, c);
        }
        fn fromInt(a: i64) [3]T {
            return .{ @floatFromInt(a), @floatFromInt(@as(u64, @bitCast(a))), @floatFromInt(@as(i32, @truncate(a))) };
        }
        fn toInt(a: T) struct { i32, i64 } {
            return .{ @trunc(a), @trunc(a) };
        }
        fn convert(a: T) struct { f32, f64 } {
            return .{ @floatCast(a), @floatCast(a) };
        }

        fn any(_: T, _: T) bool {
            return true;
        }
        fn divisible(_: T, b: T) bool {
            return b != 0;
        }

        fn run() void {
            const name = @typeName(T);
            const all = comptime pairs(T, &values, any);
            check(name ++ " arithmetic", arithmetic, all);
            check(name ++ " compare", compare, all);
            check(name ++ " divide", divide, comptime pairs(T, &values, divisible));
            inline for (values) |a| {
                check(name ++ " mulAdd", mulAdd, .{ .{ a, 3.1, 0.7 }, .{ a, a, -1.0 }, .{ a, 1.0 / 3.0, a } });
                check(name ++ " round", round, .{.{a}});
                if (a >= 0) check(name ++ " sqrt", squareRoot, .{.{a}});
                if (@abs(a) < 1e30) check(name ++ " convert", convert, .{.{a}});
            }
            check(name ++ " fromInt", fromInt, .{
                .{0}, .{1}, .{-1}, .{16777217}, .{0x7fffffff}, .{0x123456789abcdef}, .{std.math.minInt(i64)},
            });
            check(name ++ " toInt", toInt, .{ .{0.0}, .{0.99}, .{-1.5}, .{123456.7}, .{-2147483648.0} });
        }
    };
}

const Kind = enum(u8) { circle, box, none };
const Shape = union(Kind) { circle: i32, box: struct { w: i16, h: i64 }, none };
const Packed = packed struct(u32) { a: u5, b: i11, c: bool, d: u15 };
const Nested = struct { tag: u8, big: u64, parts: [3]struct { x: i16, y: u8 }, shape: Shape, last: ?i64 };

const aggregates = struct {
    fn build(x: i32) Nested {
        var n: Nested = .{
            .tag = @truncate(@as(u32, @bitCast(x))),
            .big = @as(u64, @abs(x)) << 33,
            .parts = undefined,
            .shape = .{ .box = .{ .w = @truncate(x), .h = -@as(i64, x) } },
            .last = if (x > 0) x else null,
        };
        for (&n.parts, 0..) |*p, i| p.* = .{ .x = @intCast(i * 300), .y = @intCast(i) };
        return n;
    }
    fn area(s: Shape) i64 {
        return switch (s) {
            .circle => |r| @as(i64, r) * r * 3,
            .box => |b| b.w * b.h,
            .none => -1,
        };
    }
    fn fields(bits: u32) struct { u5, i11, bool, u15, u32 } {
        var p: Packed = @bitCast(bits);
        p.b +%= 1;
        return .{ p.a, p.b, p.c, p.d, @bitCast(p) };
    }
    fn failing(x: i32) error{ Negative, Zero }!i32 {
        if (x < 0) return error.Negative;
        if (x == 0) return error.Zero;
        return x * 2;
    }
    fn errors(x: i32) i32 {
        return failing(x) catch |e| switch (e) {
            error.Negative => -100,
            error.Zero => -200,
        };
    }

    fn run() void {
        check("struct", build, .{ .{5}, .{-5}, .{0x1234567} });
        check("union", area, .{
            .{Shape{ .circle = 100000 }},
            .{Shape{ .box = .{ .w = -3, .h = 1 << 40 } }},
            .{Shape.none},
        });
        check("packed struct", fields, .{ .{0}, .{0xffffffff}, .{0x8badf00d} });
        check("error union", errors, .{ .{4}, .{0}, .{-4} });
    }
};

const slices = struct {
    const text = "The quick brown fox jumps over the lazy dog";

    fn sorted(values: [9]i32) [9]i32 {
        var copy = values;
        std.mem.sort(i32, &copy, {}, std.sort.asc(i32));
        return copy;
    }
    fn search(bytes: [text.len]u8, start: usize) struct { ?usize, ?usize, bool, usize } {
        const rest = bytes[start..];
        return .{
            std.mem.indexOf(u8, rest, "fox"),
            std.mem.lastIndexOfScalar(u8, rest, 'o'),
            std.mem.startsWith(u8, rest, "quick"),
            rest.len,
        };
    }
    fn hashes(bytes: [text.len]u8, start: usize) struct { u32, u64 } {
        return .{ std.hash.Crc32.hash(bytes[start..]), std.hash.Fnv1a_64.hash(bytes[start..]) };
    }
    fn overlap(bytes: [text.len]u8, from: usize, to: usize) [text.len]u8 {
        var copy = bytes;
        @memmove(copy[to..][0..10], copy[from..][0..10]);
        @memset(copy[30..][0..from], '.');
        return copy;
    }

    fn run() void {
        check("sort", sorted, .{
            .{.{ 5, -1, 300, 0, std.math.minInt(i32), 5, 77, std.math.maxInt(i32), -20 }},
        });
        const starts = .{ .{ text.*, 0 }, .{ text.*, 1 }, .{ text.*, 4 }, .{ text.*, 17 }, .{ text.*, text.len } };
        check("search", search, starts);
        check("hash", hashes, starts);
        check("memmove, memset", overlap, .{ .{ text.*, 0, 3 }, .{ text.*, 3, 0 }, .{ text.*, 5, 9 }, .{ text.*, 7, 6 } });
    }
};

/// Loads and stores at every alignment: lwl/lwr and swl/swr on this CPU.
const unaligned = struct {
    fn load(comptime T: type) fn ([16]u8, usize) T {
        return struct {
            fn f(bytes: [16]u8, offset: usize) T {
                return @as(*align(1) const T, @ptrCast(bytes[offset..][0..@sizeOf(T)])).*;
            }
        }.f;
    }
    fn store(comptime T: type) fn ([16]u8, usize, T) [16]u8 {
        return struct {
            fn f(bytes: [16]u8, offset: usize, value: T) [16]u8 {
                var copy = bytes;
                @as(*align(1) T, @ptrCast(copy[offset..][0..@sizeOf(T)])).* = value;
                return copy;
            }
        }.f;
    }
    fn run() void {
        const bytes: [16]u8 = "\x81\x92\xa3\xb4\xc5\xd6\xe7\xf8\x09\x1a\x2b\x3c\x4d\x5e\x6f\x70".*;
        inline for (.{ u16, i16, u32, i32, u64, f32, f64 }) |T| {
            check("align(1) load " ++ @typeName(T), load(T), .{
                .{ bytes, 0 }, .{ bytes, 1 }, .{ bytes, 2 }, .{ bytes, 3 }, .{ bytes, 4 },
            });
            check("align(1) store " ++ @typeName(T), store(T), .{
                .{ bytes, 0, 99 }, .{ bytes, 1, 99 }, .{ bytes, 2, 99 }, .{ bytes, 3, 99 }, .{ bytes, 4, 99 },
            });
        }
    }
};

export fn main() noreturn {
    inline for (.{ i8, u8, i16, u16, i32, u32, i64, u64, i24, u128 }) |T| Integer(T).run();
    inline for (.{ f32, f64 }) |T| Float(T).run();
    aggregates.run();
    slices.run();
    unaligned.run();
    bench.print("{d} checks, {d} failed\n", .{ checks, failures });
    bench.exit(failures);
}
