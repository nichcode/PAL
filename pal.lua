-- pal.lua is designed to be included standalone by external Premake workspaces
-- without requiring PAL's root premake5.lua. Load defaults if not already set.
if PAL_BUILD_STATIC == nil then
    dofile(path.join(_SCRIPT_DIR, "pal_config.lua"))
end

-- Standalone fallback: locate MinGW/GCC root when building via gmake on Windows,
-- in case pal.lua is included outside PAL's root premake5.lua.
local localGccBase = gccBasePath or ""
if localGccBase == "" and _ACTION == "gmake" and os.target() == "windows" then
    local result, _ = os.outputof("where gcc.exe 2>nul")
    if result then
        result = result:gsub("[\r\n%s]+$", "")
        if result ~= "" then
            local gccBinPath = path.getdirectory(result:gsub("\\", "/"))
            localGccBase = path.getdirectory(gccBinPath)
        end
    end
end

local function findFirstHeader(searchDirs, headerRelPath)
    for _, dir in ipairs(searchDirs) do
        if dir and dir ~= "" then
            local fullPath = path.join(dir, headerRelPath)
            if os.isfile(fullPath) then
                return dir
            end
        end
    end
    return nil
end

project "PAL2"
    language "C"
    cdialect "C99"
    visibility "Hidden"
    location(genLocation or "%{wks.location}/build")

    if PAL_BUILD_STATIC then
        kind "StaticLib"
    else
        kind "SharedLib"
        defines { "PAL_BUILD_DLL", "PAL_EXPORT" }
    end

    -- Intentionally defined here (in addition to PAL's root workspace) so PAL2
    -- compiles with valid module macros when included standalone by external projects.
    defines {
        "PAL_HAS_EVENT_MODULE=" .. (PAL_BUILD_EVENT_MODULE and "1" or "0"),
        "PAL_HAS_SYSTEM_MODULE=" .. (PAL_BUILD_SYSTEM_MODULE and "1" or "0"),
        "PAL_HAS_THREAD_MODULE=" .. (PAL_BUILD_THREAD_MODULE and "1" or "0"),
        "PAL_HAS_VIDEO_MODULE=" .. (PAL_BUILD_VIDEO_MODULE and "1" or "0"),
        "PAL_HAS_OPENGL_MODULE=" .. (PAL_BUILD_OPENGL_MODULE and "1" or "0"),
        "PAL_HAS_GRAPHICS_MODULE=" .. (PAL_BUILD_GRAPHICS_MODULE and "1" or "0")
    }

    targetdir(targetDir or "%{wks.location}/bin/%{cfg.buildcfg}")
    objdir(objDir or "%{wks.location}/build/obj/%{prj.name}/%{cfg.buildcfg}")

    includedirs {
        path.join(_SCRIPT_DIR, "include"),
        path.join(_SCRIPT_DIR, "src")
    }

    files {
        path.join(_SCRIPT_DIR, "src/*.c"),
        path.join(_SCRIPT_DIR, "src/core/*.c")
    }

    filter { "system:windows" }
        files { path.join(_SCRIPT_DIR, "src/core/win32/*.c") }

    filter { "system:linux" }
        files { path.join(_SCRIPT_DIR, "src/core/posix/*.c") }

    filter {}

    if PAL_BUILD_EVENT_MODULE then
        files { path.join(_SCRIPT_DIR, "src/event/*.c") }
    end

    if PAL_BUILD_SYSTEM_MODULE then
        files { path.join(_SCRIPT_DIR, "src/system/*.c") }

        filter { "system:windows" }
            files { path.join(_SCRIPT_DIR, "src/system/win32/*.c") }

        filter { "system:linux" }
            files { path.join(_SCRIPT_DIR, "src/system/linux/*.c") }

        filter {}
    end

    if PAL_BUILD_THREAD_MODULE then
        files { path.join(_SCRIPT_DIR, "src/thread/*.c") }

        filter { "system:windows" }
            files { path.join(_SCRIPT_DIR, "src/thread/win32/*.c") }

        filter { "system:linux" }
            files { path.join(_SCRIPT_DIR, "src/thread/posix/*.c") }

        filter {}
    end

    if PAL_BUILD_VIDEO_MODULE then
        files { path.join(_SCRIPT_DIR, "src/video/*.c") }

        if os.target() == "linux" then
            local linuxIncludeDirs = {
                "/usr/include",
                "/usr/local/include",
                "/usr/include/x86_64-linux-gnu",
                "/usr/include/aarch64-linux-gnu"
            }

            if findFirstHeader(linuxIncludeDirs, "wayland-client.h") then
                defines { "PAL_HAS_WAYLAND_BACKEND=1" }
                files { path.join(_SCRIPT_DIR, "src/video/wayland/*.c") }
            else
                defines { "PAL_HAS_WAYLAND_BACKEND=0" }
            end

            if findFirstHeader(linuxIncludeDirs, "X11/Xlib.h") then
                defines { "PAL_HAS_X11_BACKEND=1" }
                files { path.join(_SCRIPT_DIR, "src/video/x11/*.c") }
            else
                defines { "PAL_HAS_X11_BACKEND=0" }
            end
        end

        filter { "system:windows" }
            files { path.join(_SCRIPT_DIR, "src/video/win32/*.c") }

        filter {}
    end

    if PAL_BUILD_OPENGL_MODULE then
        files { path.join(_SCRIPT_DIR, "src/opengl/*.c") }

        filter { "system:windows" }
            files { path.join(_SCRIPT_DIR, "src/opengl/wgl/*.c") }

        filter { "system:linux" }
            files { path.join(_SCRIPT_DIR, "src/opengl/egl/*.c") }

        filter {}
    end

    if PAL_BUILD_GRAPHICS_MODULE then
        files {
            path.join(_SCRIPT_DIR, "src/graphics/*.c"),
            path.join(_SCRIPT_DIR, "src/graphics/debug/*.c")
        }

        -- Vulkan SDK detection
        local vulkanSdk = os.getenv("VULKAN_SDK")
        local vulkanSearchDirs = {
            vulkanSdk and path.join(vulkanSdk, "include") or nil,
            "/usr/include",
            "/usr/local/include"
        }

        local vulkanInc = findFirstHeader(vulkanSearchDirs, "vulkan/vulkan.h")
        if vulkanInc then
            defines { "PAL_HAS_VULKAN_BACKEND=1" }
            files { path.join(_SCRIPT_DIR, "src/graphics/vulkan/*.c") }
            if vulkanSdk and vulkanInc == path.join(vulkanSdk, "include") then
                includedirs { vulkanInc }
            end
        else
            defines { "PAL_HAS_VULKAN_BACKEND=0" }
        end

        -- D3D12 SDK detection
        if os.target() == "windows" then
            local d3d12SearchDirs = {}

            local winSdkDir = os.getenv("WindowsSdkDir")
            local winSdkVer = os.getenv("WindowsSDKVersion")
            if winSdkDir and winSdkVer then
                winSdkVer = winSdkVer:gsub("\\", "")
                table.insert(d3d12SearchDirs, path.join(winSdkDir, "Include", winSdkVer, "um"))
            end

            local kitsBase = "C:/Program Files (x86)/Windows Kits/10/Include"
            local versions = os.matchdirs(kitsBase .. "/*")
            table.sort(versions)
            for i = #versions, 1, -1 do
                table.insert(d3d12SearchDirs, path.join(versions[i], "um"))
            end

            if localGccBase ~= "" then
                table.insert(d3d12SearchDirs, path.join(localGccBase, "include"))
            end

            local d3d12Inc = findFirstHeader(d3d12SearchDirs, "d3d12.h")
            if d3d12Inc then
                includedirs { d3d12Inc }
                defines { "PAL_HAS_D3D12_BACKEND=1" }
                files { path.join(_SCRIPT_DIR, "src/graphics/d3d12/*.c") }
            else
                defines { "PAL_HAS_D3D12_BACKEND=0" }
            end
        else
            defines { "PAL_HAS_D3D12_BACKEND=0" }
        end
    end

    filter {}