//! Atomics from Zig: the value of every operation, and no update lost when an
//! interrupt handler changes the same counter.

const std = @import("std");
const Value = std.atomic.Value;

extern fn print(format: [*:0]const u8, a: c_int) void;
extern fn finish(code: c_int) noreturn;
extern fn irq_start() void;
extern fn irq_stop() void;

var failures: c_int = 0;

/// `id` identifies the check in the output.
fn expect(id: c_int, ok: bool) void {
    if (ok) return;
    failures += 1;
    print("FAIL check %d\n", id);
}

fn testInteger(comptime T: type, base: c_int) void {
    const a: T = @truncate(0x5aa5f05a);
    const b: T = @truncate(0x3cc30f3c);
    const high: T = @as(T, 1) << (@bitSizeOf(T) - 1) | 1;
    const S = @Int(.signed, @bitSizeOf(T));

    const global = struct {
        var v: Value(T) = .init(0);
    };
    const v = &global.v;

    v.store(a, .release);
    expect(base + 0, v.load(.acquire) == a);
    expect(base + 1, v.swap(b, .acq_rel) == a and v.raw == b);
    expect(base + 2, v.cmpxchgStrong(b, a, .seq_cst, .seq_cst) == null and v.raw == a);
    expect(base + 3, v.cmpxchgStrong(b, b, .seq_cst, .seq_cst) == a and v.raw == a);
    expect(base + 4, v.cmpxchgWeak(a, b, .monotonic, .monotonic) == null and v.raw == b);
    v.store(a, .monotonic);
    expect(base + 5, v.fetchAdd(b, .monotonic) == a and v.raw == a +% b);
    expect(base + 6, v.fetchSub(b, .monotonic) == a +% b and v.raw == a);
    expect(base + 7, v.fetchAnd(b, .monotonic) == a and v.raw == a & b);
    v.store(a, .monotonic);
    expect(base + 8, v.fetchNand(b, .monotonic) == a and v.raw == ~(a & b));
    v.store(a, .monotonic);
    expect(base + 9, v.fetchOr(b, .monotonic) == a and v.raw == a | b);
    v.store(a, .monotonic);
    expect(base + 10, v.fetchXor(b, .monotonic) == a and v.raw == a ^ b);
    v.store(high, .monotonic);
    expect(base + 11, v.fetchMin(a, .monotonic) == high and v.raw == @min(high, a));
    v.store(high, .monotonic);
    expect(base + 12, v.fetchMax(a, .monotonic) == high and v.raw == @max(high, a));

    const s: *S = @ptrCast(&v.raw);
    s.* = -3;
    expect(base + 13, @atomicRmw(S, s, .Min, 2, .seq_cst) == -3 and s.* == -3);
    expect(base + 14, @atomicRmw(S, s, .Max, 2, .seq_cst) == -3 and s.* == 2);

    v.store(0, .monotonic);
    expect(base + 15, v.bitSet(3, .seq_cst) == 0 and v.raw == 8);
    expect(base + 16, v.bitToggle(1, .seq_cst) == 0 and v.raw == 10);
    expect(base + 17, v.bitReset(3, .seq_cst) == 1 and v.raw == 2);
}

fn testOtherTypes() void {
    const State = enum(u8) { idle, busy, done };
    const global = struct {
        var flag: Value(bool) = .init(false);
        var state: Value(State) = .init(.idle);
        var float: f32 = 1.5;
        var pointer: Value(?*c_int) = .init(null);
    };
    expect(400, !global.flag.swap(true, .acquire) and global.flag.load(.acquire));
    expect(401, global.state.cmpxchgStrong(.idle, .busy, .acquire, .monotonic) == null);
    expect(402, global.state.cmpxchgStrong(.idle, .done, .acquire, .monotonic) == .busy);
    // There is no float operation to call: LLVM makes a compare-and-swap loop.
    expect(403, @atomicRmw(f32, &global.float, .Add, 2.25, .seq_cst) == 1.5 and global.float == 3.75);
    expect(404, global.pointer.swap(&failures, .acq_rel) == null and global.pointer.load(.acquire) == &failures);
}

var counter: Value(u32) = .init(0);
var small_counter: Value(u16) = .init(0);
var ticks: Value(u32) = .init(0);

export fn zig_vblank() void {
    _ = counter.fetchAdd(1, .monotonic);
    _ = small_counter.fetchAdd(1, .monotonic);
    _ = ticks.fetchAdd(1, .release);
}

fn testInterrupts() void {
    var iterations: u32 = 0;
    irq_start();
    while (ticks.load(.acquire) < 30) : (iterations += 1) {
        _ = counter.fetchAdd(1, .monotonic);
        _ = small_counter.fetchAdd(1, .monotonic);
        var old = counter.load(.monotonic);
        while (counter.cmpxchgWeak(old, old + 1, .monotonic, .monotonic)) |current| old = current;
    }
    irq_stop();
    const n = ticks.load(.monotonic);
    expect(500, counter.load(.monotonic) == 2 * iterations + n);
    expect(501, small_counter.load(.monotonic) == @as(u16, @truncate(iterations + n)));
}

export fn main() c_int {
    testInteger(u8, 100);
    testInteger(u16, 200);
    testInteger(u32, 300);
    testOtherTypes();
    print("operations: %d failed\n", failures);
    testInterrupts();
    print("with interrupts: %d failed\n", failures);
    finish(failures);
}
