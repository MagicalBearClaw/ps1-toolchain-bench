//! Helpers for ps1bench's Zig tests: output and exit through the BIOS and
//! PCSX-Redux, without C code. Import it as "bench".

const std = @import("std");
const options = @import("bench_options");

/// Call BIOS function `function` of the table at `table`: 0xa0, 0xb0 or 0xc0.
///
/// Like any o32 function, the BIOS may use the 16 bytes at its caller's $sp.
/// Zig does not know that this assembly makes a call, so it reserves them here.
/// It may also change every register passed in: "+" tells the optimizer so.
pub fn bios(table: u32, function: u32, args: [2]u32) u32 {
    var t2 = table;
    var t1 = function;
    var a0, var a1 = args;
    return asm volatile (
        \\addiu $sp, $sp, -16
        \\jalr %[t2]
        \\addiu $sp, $sp, 16
        : [result] "={$2}" (-> u32),
          [t2] "+{$10}" (t2),
          [t1] "+{$9}" (t1),
          [a0] "+{$4}" (a0),
          [a1] "+{$5}" (a1),
        :
        : .{
          .memory = true,
          .hi = true,
          .lo = true,
          .r3 = true,
          .r6 = true,
          .r7 = true,
          .r8 = true,
          .r11 = true,
          .r12 = true,
          .r13 = true,
          .r14 = true,
          .r15 = true,
          .r24 = true,
          .r25 = true,
          .r31 = true,
        });
}

/// A(3Ch), std_out_putchar.
pub fn putchar(char: u8) void {
    _ = bios(0xa0, 0x3c, .{ char, 0 });
}

fn drain(w: *std.Io.Writer, data: []const []const u8, splat: usize) std.Io.Writer.Error!usize {
    for (w.buffered()) |c| putchar(c);
    w.end = 0;
    var written: usize = 0;
    for (data, 1..) |bytes, n| {
        for (0..if (n == data.len) splat else 1) |_| {
            for (bytes) |c| putchar(c);
            written += bytes.len;
        }
    }
    return written;
}

/// Print with std.fmt through the BIOS.
pub fn print(comptime format: []const u8, args: anytype) void {
    var writer: std.Io.Writer = .{ .vtable = &.{ .drain = drain }, .buffer = &.{} };
    writer.print(format, args) catch unreachable; // drain never fails
}

/// The disc launcher's return vector (include/disc.h).
const disc_return = 0x801C0000;

/// End the test: PCSX-Redux (-testmode) exits with this code. On the hardware
/// disc (MIC-40) it goes back to the launcher instead.
pub fn exit(code: u16) noreturn {
    if (options.disc) {
        const vector: *volatile *const fn (c_int) callconv(.c) noreturn = @ptrFromInt(disc_return);
        vector.*(code);
    }
    @as(*volatile u16, @ptrFromInt(0x1f802082)).* = code;
    while (true) {}
}

/// Return `value` so that the optimizer knows nothing about it.
pub fn hide(value: anytype) @TypeOf(value) {
    var copy = value;
    return @as(*volatile @TypeOf(value), &copy).*;
}

/// For `pub const panic` in a test's root file: a failed safety check ends the
/// test with exit code 255.
pub const panic = std.debug.FullPanic(panicExit);

fn panicExit(message: []const u8, _: ?usize) noreturn {
    print("panic: {s}\n", .{message});
    exit(255);
}
