//! Prints through the BIOS. PCSX-Redux shows the text with `-stdout`.

/// BIOS function A(3Ch), std_out_putchar.
///
/// Like any o32 function, the BIOS may use the 16 bytes at its caller's $sp.
/// Zig does not know that this assembly makes a call, so it reserves them here.
fn putchar(char: u8) void {
    asm volatile (
        \\addiu $sp, $sp, -16
        \\jalr %[table]
        \\addiu $sp, $sp, 16
        :
        : [table] "{$10}" (@as(u32, 0xa0)),
          [function] "{$9}" (@as(u32, 0x3c)),
          [char] "{$4}" (@as(u32, char)),
        : .{
          .memory = true,
          .hi = true,
          .lo = true,
          .r2 = true,
          .r3 = true,
          .r5 = true,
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

/// Starts at zero only if crt0 cleared .bss.
var calls: u32 = 0;
/// Has its value only if .data was loaded.
var remaining: u32 = 3;

export fn main() void {
    while (remaining > 0) : (remaining -= 1) {
        calls += 1;
        for ("Hello from Zig, ") |c| putchar(c);
        putchar('0' + @as(u8, @intCast(calls)));
        putchar('\n');
    }
    // PCSX-Redux exits here with -testmode. Other hardware ignores it.
    @as(*volatile u16, @ptrFromInt(0x1f802082)).* = 0;
    while (true) {}
}
