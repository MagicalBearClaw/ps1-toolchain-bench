//! Hello world through BIOS putchar, then std.fmt on numbers and aggregates.

const bench = @import("bench");
pub const panic = bench.panic;

const Vector = struct { x: i16, y: i16 };

/// Starts at zero only if crt0 cleared .bss.
var zeroed: u32 = 0;
/// Has its value only if .data was loaded.
var loaded: u32 = 0x12345678;

export fn main() noreturn {
    for ("Hello from Zig\n") |c| bench.putchar(c);
    bench.print("bss {d}, data {x}\n", .{ bench.hide(zeroed), bench.hide(loaded) });
    bench.print("i32 {d}, u64 {d}, i64 {d}\n", .{
        bench.hide(@as(i32, -2147483648)),
        bench.hide(@as(u64, 18446744073709551615)),
        bench.hide(@as(i64, -9223372036854775808)),
    });
    bench.print("f32 {d}, f64 {d}, {e}\n", .{
        bench.hide(@as(f32, 0.1)),
        bench.hide(@as(f64, -1234.5678)),
        bench.hide(@as(f64, 6.02214076e23)),
    });
    bench.print("{s} {any} {any}\n", .{
        "slice",
        bench.hide(Vector{ .x = -5, .y = 7 }),
        bench.hide([3]u8{ 1, 2, 3 }),
    });
    bench.exit(0);
}
