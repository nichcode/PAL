local function getCommandOutput(cmd)
    local result, _ = os.outputof(cmd)
    if result then
        result = result:gsub("[\r\n%s]+$", "")
        if result ~= "" then
            return result:gsub("\\", "/")
        end
    end
    return nil
end

local function removeDuplicates(list)
    local seen = {}
    local out = {}

    for _, v in ipairs(list) do
        if not seen[v] then
            seen[v] = true
            table.insert(out, v)
        end
    end

    return out
end

local function write(lines, fmt, ...)
    if select("#", ...) > 0 then
        table.insert(lines, string.format(fmt, ...))
    else
        table.insert(lines, fmt)
    end
end

local function flush(filepath, lines)
    local file = io.open(filepath, "w")
    if not file then
        print("Failed to write to " .. filepath)
        return
    end
    file:write(table.concat(lines, "\n") .. "\n")
    file:close()
end

local function getConfiguredBackends()
    local backends = { "", "PAL Vulkan" }
    if os.target() == "windows" then
        table.insert(backends, "PAL D3D12")
    end

    local file = io.open("../custom_backends/backends.txt", "r")
    if file then
        for rawLine in file:lines() do
            local line = rawLine:match("^([^#]*)"):match("^%s*(.-)%s*$")
            if line and line ~= "" then
                table.insert(backends, line)
            end
        end
        file:close()
    end

    return backends
end

local function generateProperties()
    print("\n=======================================================")
    print("Generating .vscode/c_cpp_properties.json")

    local prjDefines = {}
    local prjIncludes = {}
    local workspace = premake.global.getWorkspace(workspaceName)

    for prj in premake.workspace.eachproject(workspace) do
        for _, dir in ipairs(prj.includedirs or {}) do
            table.insert(prjIncludes, dir)
        end

        for _, define in ipairs(prj.defines or {}) do
            table.insert(prjDefines, define)
        end
    end

    prjIncludes = removeDuplicates(prjIncludes)
    prjDefines = removeDuplicates(prjDefines)

    local lines = {}
    write(lines, '{')
    write(lines, '    "configurations": [')
    write(lines, '        {')
    write(lines, '            "name": "%s",', workspaceName)

    write(lines, '            "includePath": [')
    for i, dir in ipairs(prjIncludes) do
        write(lines, '                "%s"%s', dir, i < #prjIncludes and "," or "")
    end
    write(lines, '            ],')

    write(lines, '            "defines": [')
    for i, define in ipairs(prjDefines) do
        write(lines, '                "%s"%s', define, i < #prjDefines and "," or "")
    end
    write(lines, '            ],')

    write(lines, '            "compilerPath": "%s",', compilerPath)
    write(lines, '            "intelliSenseMode": "%s",', intellisenseMode)
    write(lines, '            "cStandard": "c99"')
    write(lines, '        }')
    write(lines, '    ],')
    write(lines, '    "version": 4')
    write(lines, '}')

    flush(".vscode/c_cpp_properties.json", lines)
end

local function generateTasks()
    print("\n=======================================================")
    print("Generating .vscode/tasks.json")

    local lines = {}
    write(lines, '{')
    write(lines, '    "version": "2.0.0",')
    write(lines, '    "inputs": [')
    write(lines, '        {')
    write(lines, '            "id": "action",')
    write(lines, '            "type": "pickString",')
    write(lines, '            "description": "Select an action",')
    write(lines, '            "options": [')
    write(lines, '                {')
    write(lines, '                    "label": "Build Debug",')
    write(lines, '                    "value": "config=debug"')
    write(lines, '                },')
    write(lines, '                {')
    write(lines, '                    "label": "Build Release",')
    write(lines, '                    "value": "config=release"')
    write(lines, '                },')
    write(lines, '                {')
    write(lines, '                    "label": "Clean Debug",')
    write(lines, '                    "value": "config=debug clean"')
    write(lines, '                },')
    write(lines, '                {')
    write(lines, '                    "label": "Clean Release",')
    write(lines, '                    "value": "config=release clean"')
    write(lines, '                }')
    write(lines, '            ],')
    write(lines, '            "default": "config=debug"')
    write(lines, '        }')
    write(lines, '    ],')
    write(lines, '    "tasks": [')
    write(lines, '        {')
    write(lines, '            "type": "shell",')
    write(lines, '            "label": "%s",', workspaceName)
    write(lines, '            "command": "make -C build/project -j ${input:action}",')
    
    write(lines, '            "problemMatcher": {')
    write(lines, '                "base": "$gcc",')
    write(lines, '                "fileLocation": ["relative", "${workspaceFolder}/build/project"]')
    write(lines, '            },')


    write(lines, '            "group": {')
    write(lines, '                "kind": "build",')
    write(lines, '                "isDefault": true')
    write(lines, '            }')
    write(lines, '        }')
    write(lines, '    ]')
    write(lines, '}')

    flush(".vscode/tasks.json", lines)
end

local function generateLaunch()
    print("\n=======================================================")
    print("Generating .vscode/launch.json")

    local projects = {}
    local workspace = premake.global.getWorkspace(workspaceName)
    for prj in premake.workspace.eachproject(workspace) do
        if prj.kind == "ConsoleApp" then
            table.insert(projects, prj)
        end
    end

    local backends = getConfiguredBackends()

    local extension = ""
    local gdbPath = "/usr/bin/gdb"
    if os.target() == "windows" then
        extension = ".exe"
        gdbPath = getCommandOutput("where gdb.exe 2>nul") or "gdb.exe"
    end

    local lines = {}
    write(lines, '{')
    write(lines, '    "inputs": [')
    write(lines, '        {')
    write(lines, '            "id": "program",')
    write(lines, '            "type": "pickString",')
    write(lines, '            "description": "select program",')
    write(lines, '            "options": [')
    for i, prj in ipairs(projects) do
        write(lines, '                "%s"%s', prj.name, i < #projects and "," or "")
    end
    write(lines, '            ]')
    write(lines, '        },')

    write(lines, '        {')
    write(lines, '            "id": "config",')
    write(lines, '            "type": "pickString",')
    write(lines, '            "description": "select configuration",')
    write(lines, '            "options": [')
    write(lines, '                "debug",')
    write(lines, '                "release"')
    write(lines, '            ]')
    write(lines, '        },')

    write(lines, '        {')
    write(lines, '            "id": "backend",')
    write(lines, '            "type": "pickString",')
    write(lines, '            "description": "select graphics backend",')
    write(lines, '            "default": "",')
    write(lines, '            "options": [')
    for i, backend in ipairs(backends) do
        write(lines, '                "%s"%s', backend, i < #backends and "," or "")
    end
    write(lines, '            ]')
    write(lines, '        },')

    write(lines, '        {')
    write(lines, '            "id": "adapter",')
    write(lines, '            "type": "promptString",')
    write(lines, '            "description": "select graphics adapter index",')
    write(lines, '            "default": ""')
    write(lines, '        }')
    write(lines, '    ],')

    write(lines, '    "configurations": [')
    write(lines, '        {')
    write(lines, '            "name": "${input:program}",')
    write(lines, '            "type": "cppdbg",')
    write(lines, '            "request": "launch",')
    write(lines, '            "stopAtEntry": false,')
    write(lines, '            "cwd": "${workspaceFolder}",')
    write(lines, '            "environment": [')
    write(lines, '                {')
    write(lines, '                    "name": "PAL_TEST_BACKEND",')
    write(lines, '                    "value": "${input:backend}"')
    write(lines, '                },')
    write(lines, '                {')
    write(lines, '                    "name": "PAL_TEST_ADAPTER",')
    write(lines, '                    "value": "${input:adapter}"')
    write(lines, '                }')
    write(lines, '            ],')
    write(lines, '            "externalConsole": false,')
    write(lines, '            "program": "${workspaceFolder}/bin/${input:config}/${input:program}%s",', extension)
    write(lines, '            "MIMode": "gdb",')
    write(lines, '            "miDebuggerPath": "%s",', gdbPath)
    write(lines, '            "setupCommands": [')
    write(lines, '                {')
    write(lines, '                    "description": "Let gdb load our script",')
    write(lines, '                    "text": "source ${workspaceFolder}/build/gdb-format.py",')
    write(lines, '                    "ignoreFailures": true')
    write(lines, '                },')
    write(lines, '                {')
    write(lines, '                    "description": "Enable pretty printing for gdb",')
    write(lines, '                    "text": "-enable-pretty-printing",')
    write(lines, '                    "ignoreFailures": false')
    write(lines, '                },')
    write(lines, '                {')
    write(lines, '                    "description": "Set disassembly flavor to intel",')
    write(lines, '                    "text": "-gdb-set disassembly-flavor intel",')
    write(lines, '                    "ignoreFailures": false')
    write(lines, '                }')
    write(lines, '            ]')
    write(lines, '        }')
    write(lines, '    ],')
    write(lines, '    "version": "0.2.0"')
    write(lines, '}')

    flush(".vscode/launch.json", lines)
end

local function generateSettings()
    print("\n=======================================================")
    print("Generating .vscode/settings.json")

    local lines = {}
    write(lines, '{')
    write(lines, '    "files.associations": {')
    write(lines, '        ".clang-tidy": "yaml",')
    write(lines, '        ".clang-format": "yaml"')
    write(lines, '    }')
    write(lines, '}')

    flush(".vscode/settings.json", lines)
end

local function generateGdbFormatter()
    print("\n=======================================================")
    print("Generating GDB formatter")

    local nullDev = os.ishost("windows") and "NUL" or "/dev/null"
    local candidates = {"python", "python3", "py -3"}

    for _, py in ipairs(candidates) do
        local cmd = string.format('%s scripts/gen-formatdb.py >%s 2>&1 && %s scripts/gen-format.py gdb >%s 2>&1', py,
            nullDev, py, nullDev)

        if os.execute(cmd) then
            return
        end
    end

    print("Python not found. Skipping GDB formatter generation.")
end

function generateVSCode()
    os.mkdir(".vscode")

    generateProperties()
    generateTasks()
    generateLaunch()
    generateSettings()
    generateGdbFormatter()
end
