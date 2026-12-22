-- Cycle probe for ps1bench, loaded with `pcsx-redux -dofile`.
-- Prints the CPU cycle counter when the BIOS reaches the shell (just before
-- the executable is loaded) and when the emulator quits (pcsx_exit()).
-- The listeners are globals so they are not garbage collected.
ps1bench_vsyncs = nil
ps1bench_shell = PCSX.Events.createEventListener('ExecutionFlow::ShellReached', function()
  ps1bench_vsyncs = 0
  print(string.format('BENCH_SHELL=%d', tonumber(PCSX.getCPUCycles())))
end)
ps1bench_quit = PCSX.Events.createEventListener('Quitting', function()
  print(string.format('BENCH_CYCLES=%d', tonumber(PCSX.getCPUCycles())))
end)

-- For a `frames` test, run with -exec "ps1bench_frames(n, path, code[, address])".
-- Without an address: at the n-th vsync after the executable is loaded.
-- With one: when the function at address is called for the (n + 1)-th
-- time, after n calls; exec breakpoints need -debugger.
-- Then writes the displayed picture to path as raw pixels (15-bit BGR or
-- 24-bit RGB, as the display mode is), prints its size and depth, and quits
-- with exit code `code`.
local function ps1bench_capture(path, code)
  local shot = PCSX.GPU.takeScreenShot()
  local file = Support.File.open(path, 'TRUNCATE')
  file:write(shot.data)
  file:close()
  print(string.format('BENCH_FRAME_W=%d', shot.width))
  print(string.format('BENCH_FRAME_H=%d', shot.height))
  -- An enum: 0 is 16 bits per pixel, 1 is 24.
  print(string.format('BENCH_FRAME_BPP=%d', tonumber(shot.bpp)))
  PCSX.quit(code)
end

function ps1bench_frames(n, path, code, address)
  if address then
    local calls = 0
    -- Returning false removes the breakpoint.
    ps1bench_call = PCSX.addBreakpoint(address, 'Exec', 4, 'ps1bench', function()
      calls = calls + 1
      if calls <= n then return true end
      ps1bench_capture(path, code)
      return false
    end)
    return
  end
  ps1bench_vsync = PCSX.Events.createEventListener('GPU::Vsync', function()
    if ps1bench_vsyncs == nil then return end
    ps1bench_vsyncs = ps1bench_vsyncs + 1
    if ps1bench_vsyncs == n then ps1bench_capture(path, code) end
  end)
end
