local is_win = package.config:sub(1, 1) == '\\'
local wl = is_win and ".\\build\\wl.exe" or "./build/wl"
local tmp = is_win and "tests\\out" or "tests/out"
local tmp_bin = is_win and "tests\\out.exe" or "tests/out"
local passed, failed = 0, 0

local function list_files(dir)
  local files = {}
  if is_win then
    dir = dir:gsub("/", "\\")
    local file = io.popen("dir /b " .. dir .. "\\*.w")
    if file then
      for line in file:lines() do
        table.insert(files, dir .. "\\" .. line)
      end
      file:close()
    end
    table.sort(files)
    return files
  end
  local file = io.popen("ls " .. dir .. "/*.w")
  if file then
    for line in file:lines() do
      table.insert(files, line)
    end
    file:close()
  end
  table.sort(files)
  return files
end

local function read_file(path)
  local file = io.open(path, "rb")
  if not file then return "" end
  local text = file:read("*a")
  file:close()
  return text
end

local GREEN = "\27[1;32m"
local YELLOW = "\27[33m"
local RED = "\27[1;31m"
local RESET = "\27[0m"

print("running tests:")

for _, src in ipairs(list_files("tests/files")) do
  local file = read_file(src:gsub("%.w$", ".expected"))
  local cmd = is_win and string.format('""%s" -o "%s" "%s""', wl, tmp_bin, src) or string.format('"%s" -o "%s" "%s"', wl, tmp_bin, src)
  local ok, _, code = os.execute(cmd)

  if not ok or code ~= 0 then
    print(" + " .. YELLOW .. "test " .. RESET .. src .. RED .. " [FAILED]" .. RESET)
    failed = failed + 1
  else
    local tmp_file = io.popen(tmp_bin)
    if tmp_file then
      local text = tmp_file:read("*a")
      local run_ok, _, run_code = tmp_file:close()
      if not run_ok or run_code ~= 0 then
        print(" + " .. YELLOW .. "test " .. RESET .. src .. RED .. " [FAILED]" .. RESET)
        failed = failed + 1
      else
        if text:gsub("\r\n", "\n") == file:gsub("\r\n", "\n") then
          print(" + " .. YELLOW .. "test " .. RESET .. src .. GREEN .. " [SUCCESS]" .. RESET)
          passed = passed + 1
        else
          print(" + " .. YELLOW .. "test " .. RESET .. src .. RED .. " [FAILED]" .. RESET)
          failed = failed + 1
        end
      end
      os.remove(tmp_bin)
    end
  end
end

for _, src in ipairs(list_files("tests/libc")) do
  local file = read_file(src:gsub("%.w$", ".expected"))
  local cmd = is_win and string.format('""%s" -lc -o "%s" "%s""', wl, tmp_bin, src) or string.format('"%s" -lc -o "%s" "%s"', wl, tmp_bin, src)
  local ok, _, code = os.execute(cmd)

  if not ok or code ~= 0 then
    print(" + " .. YELLOW .. "test " .. RESET .. src .. RED .. " [FAILED]" .. RESET)
    failed = failed + 1
  else
    local tmp_file = io.popen(tmp_bin)
    if tmp_file then
      local text = tmp_file:read("*a")
      local run_ok, _, run_code = tmp_file:close()
      if not run_ok or run_code ~= 0 then
        print(" + " .. YELLOW .. "test " .. RESET .. src .. RED .. " [FAILED]" .. RESET)
        failed = failed + 1
      else
        if text:gsub("\r\n", "\n") == file:gsub("\r\n", "\n") then
          print(" + " .. YELLOW .. "test " .. RESET .. src .. GREEN .. " [SUCCESS]" .. RESET)
          passed = passed + 1
        else
          print(" + " .. YELLOW .. "test " .. RESET .. src .. RED .. " [FAILED]" .. RESET)
          failed = failed + 1
        end
      end
      os.remove(tmp_bin)
    end
  end
end

print("testing assemblies:")

for _, src in ipairs(list_files("tests/files")) do
  local cmd = is_win and string.format('""%s" -S -o "%s.s" "%s""', wl, tmp, src) or string.format('"%s" -S -o "%s.s" "%s"', wl, tmp, src)
  local file = read_file(tmp .. ".s")
  local ok, _, code = os.execute(cmd)

  if not ok or code ~= 0 then
    print(" + " .. YELLOW .. "assembly " .. RESET .. src .. RED .. " [FAILED]" .. RESET)
    failed = failed + 1
  else
    local tmp_file = io.open(tmp .. ".s", "rb")
    if tmp_file ~= nil and tmp_file:seek("end") > 0 then
      print(" + " .. YELLOW .. "assembly " .. RESET .. src .. GREEN .. " [SUCCESS]" .. RESET)
      passed = passed + 1
    else
      print(" + " .. YELLOW .. "assembly " .. RESET .. src .. RED .. " [FAILED]" .. RESET)
      failed = failed + 1
    end
      if tmp_file ~= nil then tmp_file:close() end
      os.remove(tmp .. ".s")
  end
end

for _, src in ipairs(list_files("tests/libc")) do
  local cmd = is_win and string.format('""%s" -S -lc -o "%s.s" "%s""', wl, tmp, src) or string.format('"%s" -S -lc -o "%s.s" "%s"', wl, tmp, src)
  local file = read_file(tmp .. ".s")
  local ok, _, code = os.execute(cmd)

  if not ok or code ~= 0 then
    print(" + " .. YELLOW .. "assembly " .. RESET .. src .. RED .. " [FAILED]" .. RESET)
    failed = failed + 1
  else
    local tmp_file = io.open(tmp .. ".s", "rb")
    if tmp_file ~= nil and tmp_file:seek("end") > 0 then
      print(" + " .. YELLOW .. "assembly " .. RESET .. src .. GREEN .. " [SUCCESS]" .. RESET)
      passed = passed + 1
    else
      print(" + " .. YELLOW .. "assembly " .. RESET .. src .. RED .. " [FAILED]" .. RESET)
      failed = failed + 1
    end
      if tmp_file ~= nil then tmp_file:close() end
      os.remove(tmp .. ".s")
  end
end

print("testing objects:")

for _, src in ipairs(list_files("tests/files")) do
  local cmd = is_win and string.format('""%s" -c -o "%s.o" "%s""', wl, tmp, src) or string.format('"%s" -c -o "%s.o" "%s"', wl, tmp, src)
  local file = read_file(tmp .. ".o")
  local ok, _, code = os.execute(cmd)

  if not ok or code ~= 0 then
    print(" + " .. YELLOW .. "object " .. RESET .. src .. RED .. " [FAILED]" .. RESET)
    failed = failed + 1
  else
    local tmp_file = io.open(tmp .. ".o", "rb")
    if tmp_file ~= nil and tmp_file:seek("end") > 0 then
      print(" + " .. YELLOW .. "object " .. RESET .. src .. GREEN .. " [SUCCESS]" .. RESET)
      passed = passed + 1
    else
      print(" + " .. YELLOW .. "object " .. RESET .. src .. RED .. " [FAILED]" .. RESET)
      failed = failed + 1
    end
      if tmp_file ~= nil then tmp_file:close() end
      os.remove(tmp .. ".o")
  end
end

for _, src in ipairs(list_files("tests/libc")) do
  local cmd = is_win and string.format('""%s" -c -lc -o "%s.o" "%s""', wl, tmp, src) or string.format('"%s" -c -lc -o "%s.o" "%s"', wl, tmp, src)
  local file = read_file(tmp .. ".o")
  local ok, _, code = os.execute(cmd)

  if not ok or code ~= 0 then
    print(" + " .. YELLOW .. "object " .. RESET .. src .. RED .. " [FAILED]" .. RESET)
    failed = failed + 1
  else
    local tmp_file = io.open(tmp .. ".o", "rb")
    if tmp_file ~= nil and tmp_file:seek("end") > 0 then
      print(" + " .. YELLOW .. "object " .. RESET .. src .. GREEN .. " [SUCCESS]" .. RESET)
      passed = passed + 1
    else
      print(" + " .. YELLOW .. "object " .. RESET .. src .. RED .. " [FAILED]" .. RESET)
      failed = failed + 1
    end
      if tmp_file ~= nil then tmp_file:close() end
      os.remove(tmp .. ".o")
  end
end

print("testing build:")

local cmd = is_win and string.format('cd /d "%s" && ..\\..\\build\\wl.exe build', "tests\\config") or string.format('cd "%s" && ../../build/wl build', "tests/config")
local ok, _, code = os.execute(cmd);

if not ok or code ~= 0 then
  print(" + " .. YELLOW .. "build " .. RED .. " [FAILED]" .. RESET)
  failed = failed + 1
else
  local file = is_win and read_file("tests\\config\\main.expected") or read_file("tests/config/main.expected")
  local test_file = is_win and io.popen("tests\\config\\test_config.exe") or io.popen("tests/config/test_config")
  if test_file then
    local text = test_file:read("*a")
    local run_ok, _, run_code = test_file:close()
    if not run_ok or run_code ~= 0 then
      print(" + " .. YELLOW .. "build " .. RED .. "[FAILED]" .. RESET)
      failed = failed + 1
    else
      if text:gsub("\r\n", "\n") == file:gsub("\r\n", "\n") then
        print(" + " .. YELLOW .. "build " .. GREEN .. "[SUCCESS]" .. RESET)
        passed = passed + 1
      else
        print(" + " .. YELLOW .. "build " .. RED .. "[FAILED]" .. RESET)
        failed = failed + 1
      end
    end
  end
  local _ = is_win and os.remove("tests\\config\\test_config.exe") or os.remove("tests/config/test_config")
end

print("success " .. passed .. ", failed " .. failed)
os.exit(failed > 0 and 1 or 0)
