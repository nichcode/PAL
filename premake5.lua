dofile("pal_config.lua")
dofile("scripts/vscode.lua")
dofile("scripts/commands.lua")

newoption {
    trigger = "compiler",
    description = "Choose a C compiler",
    value = "COMPILER",
    allowed = {
        { "gcc", "GNU GCC" },
        { "clang", "Clang" },
        { "msvc", "MSVC" }
    }
}

newoption {
    trigger = "override",
    description = "Override the build options with the default"
}

targetDir   = _MAIN_SCRIPT_DIR .. "/bin/%{cfg.buildcfg}"
objDir      = _MAIN_SCRIPT_DIR .. "/build"
genLocation = _MAIN_SCRIPT_DIR .. "/build/project"

workspaceName = "PALWorkspace"
compilerPath = ""
intellisenseMode = ""
mingwFlags = {}

local gccBasePath = ""

-- Windows binaries can be installed in custom locations on a user's system.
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

if _OPTIONS["override"] then
    PAL_BUILD_STATIC = false
    PAL_BUILD_TESTS = true
    PAL_GENERATE_COMPILE_COMMANDS = true
    PAL_BUILD_ABI_DUMP = true
    PAL_BUILD_EVENT_MODULE = true
    PAL_BUILD_SYSTEM_MODULE = true
    PAL_BUILD_THREAD_MODULE = true
    PAL_BUILD_VIDEO_MODULE = true
    PAL_BUILD_OPENGL_MODULE = true
    PAL_BUILD_GRAPHICS_MODULE = true
end

premake.override(premake.action, "call", function(base, action)
    base(action)

    if action == "gmake" and PAL_GENERATE_VSCODE then
        generateVSCode()
    end

    if PAL_GENERATE_COMPILE_COMMANDS then
        generateCompileCommands()
    end

    if PAL_BUILD_TESTS then
        generateTests()
    end
end)

workspace(workspaceName)
    multiprocessorcompile "On"
    cdialect "C99"
    architecture "x64"
    language "C"

    location(genLocation)
    configurations { "debug", "release" }

    filter { "system:windows", "configurations:*" }
        systemversion "latest"

    filter "configurations:debug"
        symbols "on"
        runtime "Debug"
        defines { "DEBUG" }

    filter "configurations:release"
        symbols "off"
        runtime "Release"
        optimize "full"
        defines { "NDEBUG" }
        linktimeoptimization "On"

    filter { "configurations:release", "toolset:gcc or clang" }
        buildoptions { "-fvisibility=hidden" }

    filter {}

    if _ACTION == "gmake" then
        if os.target() == "windows" then
            local gccPath = getCommandOutput("where gcc.exe 2>nul")
            if gccPath then
                local gccBinPath = path.getdirectory(gccPath)
                gccBasePath = path.getdirectory(gccBinPath)
            end

            if _OPTIONS["compiler"] == "clang" then
                toolset("clang")

                mingwFlags = {
                    "-target x86_64-w64-windows-gnu",
                    "-fdiagnostics-absolute-paths"
                }
                if gccBasePath ~= "" then
                    table.insert(mingwFlags, "-I" .. gccBasePath .. "/include")
                    table.insert(mingwFlags, "-I" .. gccBasePath .. "/ucrt/include")
                    table.insert(mingwFlags, "-I" .. gccBasePath .. "/mingw/include")
                end

                buildoptions(mingwFlags)

                if gccBasePath ~= "" then
                    linkoptions {
                        "-target x86_64-w64-windows-gnu",
                        "-L" .. gccBasePath .. "/lib",
                        "-L" .. gccBasePath .. "/mingw/lib"
                    }
                end

                intellisenseMode = "windows-clang-x64"
                compilerPath = getCommandOutput("where clang.exe 2>nul") or ""
            else
                buildoptions { "-ffile-prefix-map=../../=" .. _MAIN_SCRIPT_DIR .. "/" }
                intellisenseMode = "gcc-x64"
                compilerPath = gccPath or ""
            end
        else
            -- Linux
            if _OPTIONS["compiler"] == "clang" then
                toolset("clang")
                buildoptions { "-fdiagnostics-absolute-paths" }
                intellisenseMode = "linux-clang-x64"
                compilerPath = "/usr/bin/clang"
            else
                buildoptions { "-ffile-prefix-map=../../=" .. _MAIN_SCRIPT_DIR .. "/" }
                intellisenseMode = "linux-gcc-x64"
                compilerPath = "/usr/bin/gcc"
            end
        end

        buildoptions {
            "-Wno-switch",
            "-Wno-switch-enum",
            "-Wall",
            "-Wextra",
            "-Wpedantic",
            "-Wconversion",
            "-Wsign-conversion",
            "-Werror",
            "-Wno-cast-function-type"
        }
    end

    if _ACTION == "vs2022" or _ACTION == "vs2026" then
        if _OPTIONS["compiler"] == "clang" then
            toolset("clang")
        end

        defines { "_CRT_SECURE_NO_WARNINGS" }

        buildoptions {
            "/W4",
            "/WX",
            "/FC"
        }

        disablewarnings {
            "6387",
            "4018",
            "4133",
            "4101"
        }
    end

    filter {}
    staticruntime(PAL_BUILD_STATIC and "on" or "off")

    defines {
        "PAL_HAS_EVENT_MODULE=" .. (PAL_BUILD_EVENT_MODULE and "1" or "0"),
        "PAL_HAS_SYSTEM_MODULE=" .. (PAL_BUILD_SYSTEM_MODULE and "1" or "0"),
        "PAL_HAS_THREAD_MODULE=" .. (PAL_BUILD_THREAD_MODULE and "1" or "0"),
        "PAL_HAS_VIDEO_MODULE=" .. (PAL_BUILD_VIDEO_MODULE and "1" or "0"),
        "PAL_HAS_OPENGL_MODULE=" .. (PAL_BUILD_OPENGL_MODULE and "1" or "0"),
        "PAL_HAS_GRAPHICS_MODULE=" .. (PAL_BUILD_GRAPHICS_MODULE and "1" or "0")
    }

    include "pal.lua"

    if PAL_BUILD_TESTS then
        include "tests/tests.lua"
    end

    if PAL_BUILD_ABI_DUMP then
        include "tools/abi-dump/abi-dump.lua"
    end