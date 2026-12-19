//! The Zig half of the o32 ABI test; main.c describes the functions.

const S1 = extern struct { a: u8 };
const S2 = extern struct { a: u16 };
const S3 = extern struct { a: [3]u8 };
const S4 = extern struct { a: u32 };
const S5 = extern struct { a: [5]u8 };
const S6 = extern struct { a: [3]u16 };
const S7 = extern struct { a: [7]u8 };
const S8 = extern struct { a: u32, b: u32 };
const S11 = extern struct { a: [11]u8 };
const S12 = extern struct { a: u32, b: u32, c: u32 };
const S20 = extern struct { a: [5]u32 };
const S64 = extern struct { a: [16]u32 };
const Mixed = extern struct { a: u8, b: u16, c: u32 };
const LongLong = extern struct { a: u64 };
const IntLongLong = extern struct { a: u32, b: u64 };
const LongLong3 = extern struct { a: [3]u64 };
const Float = extern struct { a: f32 };
const Float2 = extern struct { a: f32, b: f32 };
const Double = extern struct { a: f64 };
const Double2 = extern struct { a: f64, b: f64 };
const Nested = extern struct { a: S2, b: S6 };
const Bits = extern struct { bits: packed struct(u32) { a: u3, b: u11, c: u18 } };
const U2 = extern union { a: u8, b: u16 };
const U4 = extern union { a: u32, b: u8 };
const U5 = extern union { a: [5]u8, b: u8 };
const U8 = extern union { a: [2]u32, b: u8 };
const ULongLong = extern union { a: u64, b: u32 };
const UDouble = extern union { a: f64, b: u32 };
const U16 = extern union { a: [4]u32, b: u16 };

const aggregates = .{
    .{ "S1", S1, 0 },               .{ "S2", S2, 0 },             .{ "S3", S3, 0 },
    .{ "S4", S4, 0 },               .{ "S5", S5, 0 },             .{ "S6", S6, 0 },
    .{ "S7", S7, 0 },               .{ "S8", S8, 0 },             .{ "S11", S11, 0 },
    .{ "S12", S12, 0 },             .{ "S20", S20, 0 },           .{ "S64", S64, 0 },
    .{ "Mixed", Mixed, 0x2 },       .{ "LongLong", LongLong, 0 }, .{ "IntLongLong", IntLongLong, 0xf0 },
    .{ "LongLong3", LongLong3, 0 }, .{ "Float", Float, 0 },       .{ "Float2", Float2, 0 },
    .{ "Double", Double, 0 },       .{ "Double2", Double2, 0 },   .{ "Nested", Nested, 0 },
    .{ "Bits", Bits, 0 },           .{ "U2", U2, 0 },             .{ "U4", U4, 0 },
    .{ "U5", U5, 0 },               .{ "U8", U8, 0 },             .{ "ULongLong", ULongLong, 0 },
    .{ "UDouble", UDouble, 0 },     .{ "U16", U16, 0 },
};

extern fn check(who: [*:0]const u8, what_type: [*:0]const u8, what: [*:0]const u8, ok: c_int) void;

fn expect(what_type: [*:0]const u8, what: [*:0]const u8, ok: bool) void {
    check("zig->c", what_type, what, @intFromBool(ok));
}

fn pattern(i: usize, seed: c_int) u8 {
    return @truncate(@as(c_uint, @bitCast(seed)) +% i *% 7 +% 1);
}

fn fill(p: anytype, seed: c_int) void {
    const bytes: *volatile [@sizeOf(@TypeOf(p.*))]u8 = @ptrCast(p);
    for (bytes, 0..) |*b, i| b.* = pattern(i, seed);
}

fn same(p: anytype, seed: c_int, pad: u32) bool {
    const bytes: *const volatile [@sizeOf(@TypeOf(p.*))]u8 = @ptrCast(p);
    for (bytes, 0..) |*b, i| {
        if (i < 32 and (pad >> @intCast(i)) & 1 != 0) continue;
        if (b.* != pattern(i, seed)) return false;
    }
    return true;
}

fn Aggregate(comptime name: [:0]const u8, comptime T: type, comptime pad: u32) type {
    return struct {
        const First = fn (T, c_int) callconv(.c) c_int;
        const Second = fn (c_int, T, c_int) callconv(.c) c_int;
        const Fourth = fn (c_int, c_int, c_int, T, c_int) callconv(.c) c_int;
        const Ret = fn (c_int) callconv(.c) T;

        fn first(s: T, b: c_int) callconv(.c) c_int {
            return @intFromBool(same(&s, 1, pad) and b == -2);
        }
        fn second(a: c_int, s: T, b: c_int) callconv(.c) c_int {
            return @intFromBool(a == 11 and same(&s, 2, pad) and b == -3);
        }
        fn fourth(a: c_int, b: c_int, c: c_int, s: T, d: c_int) callconv(.c) c_int {
            return @intFromBool(a == 11 and b == 12 and c == 13 and same(&s, 3, pad) and d == -4);
        }
        fn ret(seed: c_int) callconv(.c) T {
            var s: T = undefined;
            fill(&s, seed);
            return s;
        }

        fn exportAll() void {
            @export(&first, .{ .name = "zig_first_" ++ name });
            @export(&second, .{ .name = "zig_second_" ++ name });
            @export(&fourth, .{ .name = "zig_fourth_" ++ name });
            @export(&ret, .{ .name = "zig_ret_" ++ name });
        }

        noinline fn callC() void {
            const size = @extern(*const u32, .{ .name = "c_size_" ++ name });
            const alignment = @extern(*const u32, .{ .name = "c_align_" ++ name });
            expect(name, "layout", size.* == @sizeOf(T) and alignment.* == @alignOf(T));

            var s: T = undefined;
            fill(&s, 1);
            expect(name, "first", @extern(*const First, .{ .name = "c_first_" ++ name })(s, -2) == 1);
            fill(&s, 2);
            expect(name, "second", @extern(*const Second, .{ .name = "c_second_" ++ name })(11, s, -3) == 1);
            fill(&s, 3);
            expect(name, "fourth", @extern(*const Fourth, .{ .name = "c_fourth_" ++ name })(11, 12, 13, s, -4) == 1);
            s = @extern(*const Ret, .{ .name = "c_ret_" ++ name })(5);
            expect(name, "return", same(&s, 5, pad));
        }
    };
}

comptime {
    for (aggregates) |a| Aggregate(a[0], a[1], a[2]).exportAll();
}

const Color = enum(c_int) { red = 1, green = 0x12345678 };

export fn zig_narrow(a: i8, b: u8, c: i16, d: u16, e: bool, f: i8) c_int {
    return @intFromBool(opaqueInt(a) == -5 and opaqueInt(b) == 250 and opaqueInt(c) == -300 and
        opaqueInt(d) == 65000 and e and opaqueInt(f) == -6);
}
export fn zig_longs(a: c_int, b: i64, c: c_int, d: u64) c_int {
    return @intFromBool(a == 1 and b == -0x123456789abcdef and c == 2 and d == 0xfedcba9876543210);
}
export fn zig_floats(a: f32, b: f32, c: c_int, d: f32) c_int {
    return @intFromBool(a == 1.5 and b == -2.25 and c == 3 and d == 4.75);
}
export fn zig_doubles(a: c_int, b: f64, c: f32, d: f64) c_int {
    return @intFromBool(a == 1 and b == 1.0e100 and c == 0.5 and d == -3.125);
}
export fn zig_float_double(a: f32, b: f64) c_int {
    return @intFromBool(a == 1.5 and b == -2.5);
}
export fn zig_pointer(p: *const c_int, e: Color) c_int {
    return @intFromBool(p.* == 77 and e == .green);
}
export fn zig_ret_i8(x: c_int) i8 {
    return @truncate(x);
}
export fn zig_ret_u16(x: c_int) u16 {
    return @truncate(@as(c_uint, @bitCast(x)));
}
export fn zig_ret_bool(x: c_int) bool {
    return x != 0;
}
export fn zig_ret_i64(x: c_int) i64 {
    return @as(i64, x) * 0x100000001;
}
export fn zig_ret_float(x: c_int) f32 {
    return @as(f32, @floatFromInt(x)) + 0.5;
}
export fn zig_ret_double(x: c_int) f64 {
    return @as(f64, @floatFromInt(x)) + 0.25;
}
export fn zig_variadic(n: c_int, ...) c_int {
    var ap = @cVaStart();
    defer @cVaEnd(&ap);
    var ok = n == 4;
    ok = @cVaArg(&ap, c_int) == -1 and ok;
    ok = @cVaArg(&ap, i64) == 0x1122334455667788 and ok;
    ok = @cVaArg(&ap, f64) == 2.5 and ok;
    ok = @cVaArg(&ap, c_int) == 42 and ok;
    return @intFromBool(ok);
}

extern fn c_narrow(i8, u8, i16, u16, bool, i8) c_int;
extern fn c_longs(c_int, i64, c_int, u64) c_int;
extern fn c_floats(f32, f32, c_int, f32) c_int;
extern fn c_doubles(c_int, f64, f32, f64) c_int;
extern fn c_float_double(f32, f64) c_int;
extern fn c_pointer(*const c_int, Color) c_int;
extern fn c_ret_i8(c_int) i8;
extern fn c_ret_u16(c_int) u16;
extern fn c_ret_bool(c_int) bool;
extern fn c_ret_i64(c_int) i64;
extern fn c_ret_float(c_int) f32;
extern fn c_ret_double(c_int) f64;
extern fn c_first_S1(S1, c_int) c_int;
extern fn c_first_S3(S3, c_int) c_int;
extern fn c_first_S5(S5, c_int) c_int;
extern fn c_variadic(c_int, ...) c_int;

/// Keeps the compiler from computing the arguments and results early.
fn opaqueInt(x: c_int) c_int {
    return asm volatile (""
        : [out] "=r" (-> c_int),
        : [in] "0" (x),
    );
}

fn callCScalars() void {
    const x: c_int = 77;
    expect("narrow", "args", c_narrow(
        @truncate(opaqueInt(-5)),
        @truncate(@as(c_uint, @bitCast(opaqueInt(250)))),
        @truncate(opaqueInt(-300)),
        @truncate(@as(c_uint, @bitCast(opaqueInt(65000)))),
        opaqueInt(1) != 0,
        @truncate(opaqueInt(-6)),
    ) == 1);
    expect("i64", "args", c_longs(opaqueInt(1), -0x123456789abcdef, 2, 0xfedcba9876543210) == 1);
    expect("float", "args", c_floats(1.5, -2.25, 3, 4.75) == 1);
    expect("double", "args", c_doubles(1, 1.0e100, 0.5, -3.125) == 1);
    expect("float, double", "args", c_float_double(1.5, -2.5) == 1);
    expect("pointer, enum", "args", c_pointer(&x, .green) == 1);
    expect("i8", "return", opaqueInt(c_ret_i8(opaqueInt(0x1fb))) == -5);
    expect("u16", "return", opaqueInt(c_ret_u16(opaqueInt(0x1fde8))) == 65000);
    expect("bool", "return", c_ret_bool(opaqueInt(4)));
    expect("i64", "return", c_ret_i64(opaqueInt(-9)) == -9 * 0x100000001);
    expect("float", "return", c_ret_float(opaqueInt(7)) == 7.5);
    expect("double", "return", c_ret_double(opaqueInt(-7)) == -6.75);

    // Odd sizes are passed as whole words: the optimizer sees these values, so
    // reading past the end of one could go wrong here.
    expect("S1", "constant", c_first_S1(.{ .a = 2 }, -2) == 1);
    expect("S3", "constant", c_first_S3(.{ .a = .{ 2, 9, 16 } }, -2) == 1);
    expect("S5", "constant", c_first_S5(.{ .a = .{ 2, 9, 16, 23, 30 } }, -2) == 1);

    var s: S8 = undefined;
    fill(&s, 9);
    expect("variadic", "args", c_variadic(
        5,
        @as(c_int, -1),
        @as(i64, 0x1122334455667788),
        @as(f64, 2.5),
        @as(c_int, 42),
        s,
    ) == 1);
}

export fn zig_calls_c() void {
    inline for (aggregates) |a| Aggregate(a[0], a[1], a[2]).callC();
    callCScalars();
}
