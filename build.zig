//! The `psx` package: build PS1 programs with the PS1 Zig fork.
//!
//! ```zig
//! const psx = @import("psx");
//!
//! const program = psx.addExecutable(b, .{
//!     .name = "hello",
//!     .root_module = b.createModule(.{
//!         .root_source_file = b.path("src/main.zig"),
//!         .target = psx.resolveTarget(b),
//!         .optimize = b.standardOptimizeOption(.{}),
//!     }),
//!     .output = psx.outputOption(b),
//! });
//! program.install();
//! ```
//!
//! The program starts in nugget's crt0, which clears .bss and calls the root
//! module's `export fn main`. See README.md, "Zig programs".

const std = @import("std");

const Package = @This();

/// What to make from the program.
pub const Output = enum {
    /// Linked ELF, with symbols. Emulators and debuggers load it.
    elf,
    /// PS-X EXE: what the BIOS loads from a disc.
    exe,
    /// CPE, the Psy-Q debugger format.
    cpe,
    /// The PS-X EXE's contents without the header, for custom loaders.
    bin,

    pub fn extension(output: Output) []const u8 {
        return switch (output) {
            .elf => ".elf",
            .exe => ".ps-exe",
            .cpe => ".cpe",
            .bin => ".bin",
        };
    }
};

/// `-Doutput=elf|exe|cpe|bin`, by default exe.
pub fn outputOption(b: *std.Build) Output {
    return b.option(Output, "output", "Output format (default: exe)") orelse .exe;
}

/// The only PS1 target: mipsel-psx with the r3000a CPU.
pub fn resolveTarget(b: *std.Build) std.Build.ResolvedTarget {
    return b.resolveTargetQuery(.{ .cpu_arch = .mipsel, .os_tag = .psx });
}

pub const ExecutableOptions = struct {
    name: []const u8,
    /// Its target must be `resolveTarget(b)`. Use each module for one
    /// executable: crt0 is added to it.
    root_module: *std.Build.Module,
    output: Output = .exe,
    /// Directory of the PS1 LLVM fork's llvm-psxexe and llvm-objcopy. They are
    /// also searched in `--search-prefix` directories and PATH.
    llvm_bin: ?[]const u8 = null,
};

pub fn addExecutable(b: *std.Build, options: ExecutableOptions) *Program {
    const runtime = b.dependencyFromBuildZig(Package, .{}).path("runtime");
    const module = options.root_module;

    module.addIncludePath(runtime);
    module.addAssemblyFile(runtime.path(b, "common/crt0/crt0.s"));
    // Nothing unwinds the stack, and the linker scripts have no place for the
    // tables: they would be loaded into RAM.
    if (module.unwind_tables == null) module.unwind_tables = .none;

    const elf = b.addExecutable(.{ .name = options.name, .root_module = module });
    elf.entry = .{ .symbol_name = "_start" };
    elf.link_gc_sections = true;
    elf.link_function_sections = true;
    elf.link_data_sections = true;
    elf.setLinkerScript(linkerScript(b, options.output));

    const program = b.allocator.create(Program) catch @panic("OOM");
    program.* = .{
        .owner = b,
        .name = options.name,
        .output = options.output,
        .elf = elf,
        .image = undefined,
    };
    program.image = switch (options.output) {
        .elf => elf.getEmittedBin(),
        .exe => image: {
            const run = llvmTool(b, options.llvm_bin, "llvm-psxexe");
            run.addFileArg(elf.getEmittedBin());
            run.addArg("-o");
            break :image run.addOutputFileArg(program.fileName());
        },
        // cpe.ld puts the CPE header in the image.
        .cpe, .bin => image: {
            const run = llvmTool(b, options.llvm_bin, "llvm-objcopy");
            run.addArgs(&.{ "-O", "binary" });
            if (options.output == .bin) run.addArgs(&.{ "-R", ".PSX_EXE_Header" });
            run.addFileArg(elf.getEmittedBin());
            break :image run.addOutputFileArg(program.fileName());
        },
    };
    return program;
}

pub const Program = struct {
    owner: *std.Build,
    name: []const u8,
    output: Output,
    elf: *std.Build.Step.Compile,
    /// The file in the chosen output format.
    image: std.Build.LazyPath,

    pub fn fileName(program: *const Program) []const u8 {
        return program.owner.fmt("{s}{s}", .{ program.name, program.output.extension() });
    }

    /// Copy the image to `zig-out/bin` as part of `zig build`.
    pub fn install(program: *const Program) void {
        const b = program.owner;
        b.getInstallStep().dependOn(&b.addInstallBinFile(program.image, program.fileName()).step);
    }

    /// Start the program in PCSX-Redux. A .bin does not say where it goes in
    /// RAM, so its ELF runs instead.
    pub fn addRun(program: *const Program, options: RunOptions) *std.Build.Step.Run {
        const b = program.owner;
        const run = std.Build.Step.Run.create(b, b.fmt("run {s} in PCSX-Redux", .{program.name}));
        run.addFileArg(b.findProgramLazy(.{
            .names = if (options.pcsx_redux) |path| b.dupeStrings(&.{path}) else &.{"pcsx-redux"},
        }));
        run.addArgs(&.{ "-stdout", "-run" });
        if (options.bios) |bios| run.addArgs(&.{ "-bios", bios });
        run.addArg("-loadexe");
        run.addFileArg(if (program.output == .bin) program.elf.getEmittedBin() else program.image);
        return run;
    }
};

pub const RunOptions = struct {
    /// Path of the pcsx-redux executable. By default it is searched in PATH.
    pcsx_redux: ?[]const u8 = null,
    /// BIOS image. By default PCSX-Redux uses the one in its settings.
    bios: ?[]const u8 = null,
};

fn llvmTool(b: *std.Build, llvm_bin: ?[]const u8, name: []const u8) *std.Build.Step.Run {
    const run = std.Build.Step.Run.create(b, name);
    run.addFileArg(b.findProgramLazy(.{
        .names = if (llvm_bin) |dir| b.dupeStrings(&.{b.pathJoin(&.{ dir, name })}) else b.dupeStrings(&.{name}),
    }));
    return run;
}

/// nugget's script, changed to produce an ELF: a debugger needs the symbols,
/// and the other formats are made from it.
fn linkerScript(b: *std.Build, output: Output) std.Build.LazyPath {
    const script, const name = switch (output) {
        .elf, .exe, .bin => .{ comptime elfScript(@embedFile("runtime/ps-exe.ld")), "ps-exe.ld" },
        .cpe => .{ comptime elfScript(@embedFile("runtime/cpe.ld")), "cpe.ld" },
    };
    return b.addWriteFiles().add(name, script);
}

fn elfScript(comptime nugget: []const u8) []const u8 {
    @setEvalBranchQuota(100_000);
    const binary = "OUTPUT_FORMAT(\"binary\")";
    const at = std.mem.indexOf(u8, nugget, binary) orelse
        @compileError("the nugget linker script has no " ++ binary);
    // nooverlay.ld defines a symbol the other scripts use.
    return nugget[0..at] ++ @embedFile("runtime/nooverlay.ld") ++ nugget[at + binary.len ..];
}

pub fn build(b: *std.Build) void {
    _ = b;
}
