const std = @import("std");
const psx = @import("psx");

pub fn build(b: *std.Build) void {
    const program = psx.addExecutable(b, .{
        .name = "hello",
        .root_module = b.createModule(.{
            .root_source_file = b.path("src/main.zig"),
            .target = psx.resolveTarget(b),
            .optimize = b.standardOptimizeOption(.{}),
        }),
        .output = psx.outputOption(b),
        .llvm_bin = b.option([]const u8, "llvm-bin", "Directory with llvm-psxexe and llvm-objcopy"),
    });
    program.install();

    const run = program.addRun(.{
        .pcsx_redux = b.option([]const u8, "pcsx-redux", "Path of pcsx-redux (default: from PATH)"),
        .bios = b.option([]const u8, "bios", "BIOS image (default: from PCSX-Redux's settings)"),
    });
    // Arguments after `--` go to PCSX-Redux.
    run.addPassthruArgs();
    b.step("run", "Run the program in PCSX-Redux").dependOn(&run.step);
}
