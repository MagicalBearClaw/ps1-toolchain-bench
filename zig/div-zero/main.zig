//! @divTrunc by zero. Without safety checks it is illegal behavior, and the
//! check LLVM adds to each division stops the CPU with `break 7`, as GCC's
//! does. With them it panics. @setRuntimeSafety makes both happen in every
//! mode.

const std = @import("std");
const bench = @import("bench");

pub const panic = std.debug.FullPanic(onPanic);

var panic_expected = false;

fn onPanic(message: []const u8, _: ?usize) noreturn {
    bench.print("panic: {s}\n", .{message});
    bench.exit(if (panic_expected) 0 else 255);
}

/// What the BIOS saves of an interrupted thread.
const Thread = extern struct {
    flags: [2]u32,
    gpr: [32]u32,
    pc: u32,
    hi: u32,
    lo: u32,
    sr: u32,
    cause: u32,
};

const HandlerInfo = extern struct {
    next: ?*HandlerInfo = null,
    handler: ?*const fn (c_int) callconv(.c) void,
    verifier: *const fn () callconv(.c) c_int,
    padding: u32 = 0,
};

var break_handler: HandlerInfo = .{ .handler = null, .verifier = onException };
var breaks: u32 = 0;
var break_code: u32 = 0;

/// Runs in the BIOS exception handler. Steps over a `break` and records its code.
fn onException() callconv(.c) c_int {
    const current: *const *const *Thread = @ptrFromInt(0x80000108);
    const thread = current.*.*;
    const breakpoint = 9;
    if (thread.cause >> 2 & 0x1f != breakpoint) return 0;
    const instruction = @as(*const u32, @ptrFromInt(thread.pc)).*;
    const count: *volatile u32 = &breaks;
    count.* += 1;
    @as(*volatile u32, &break_code).* = instruction >> 16;
    thread.pc += 4;
    // B(17h), ReturnFromException. The handlers after this one would treat the
    // exception as unresolved.
    _ = bench.bios(0xb0, 0x17, .{ 0, 0 });
    unreachable;
}

/// EnterCriticalSection (1) or ExitCriticalSection (2).
fn criticalSection(function: u32) void {
    var a0 = function;
    asm volatile ("syscall"
        : [a0] "+{$4}" (a0),
        :
        : .{ .memory = true, .r2 = true, .r3 = true });
}

fn unchecked(comptime T: type) fn (T, T) T {
    return struct {
        fn f(a: T, b: T) T {
            @setRuntimeSafety(false);
            return @divTrunc(a, b);
        }
    }.f;
}

fn checked(a: i32, b: i32) i32 {
    @setRuntimeSafety(true);
    return @divTrunc(a, b);
}

fn divide(comptime T: type, b: T) void {
    _ = bench.hide(@call(.never_inline, unchecked(T), .{ bench.hide(@as(T, 100)), bench.hide(b) }));
    bench.print("unchecked {s} 100 / {d}: {d} breaks, code {d}\n", .{
        @typeName(T), b, bench.hide(breaks), bench.hide(break_code),
    });
}

export fn main() noreturn {
    criticalSection(1);
    // C(02h), SysEnqIntRP, priority 0.
    _ = bench.bios(0xc0, 0x02, .{ 0, @intFromPtr(&break_handler) });
    criticalSection(2);

    divide(i32, 7);
    divide(i32, 0);
    divide(u32, 0);

    bench.print("checked 100 / 7 = {d}\n", .{@call(.never_inline, checked, .{ bench.hide(@as(i32, 100)), bench.hide(@as(i32, 7)) })});
    panic_expected = true;
    _ = bench.hide(@call(.never_inline, checked, .{ bench.hide(@as(i32, 100)), bench.hide(@as(i32, 0)) }));
    bench.print("no panic\n", .{});
    bench.exit(1);
}
