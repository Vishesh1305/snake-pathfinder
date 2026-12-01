newoption { trigger = "target-arch", value = "ARCH", description = "Target CPU architecture", allowed = {{"x64", "Intel/AMD 64-bit"}, {"ARM64", "Apple Silicon"}} }
local targetArch = _OPTIONS["target-arch"] or (os.host() == "macosx" and os.outputof("uname -m"):find("arm64") and "ARM64" or "x64")

workspace "Snake"
    location "Build"
    configurations { "Debug", "Release", "Distribution" }
    architecture(targetArch)
    startproject "SnakeGame"
    staticruntime "On"
    multiprocessorcompile "On"
    filter "system:windows"
        systemversion "latest"
    filter "configurations:Debug"
        symbols "On"
        optimize "Off"
    filter "configurations:Release"
        symbols "On"
        optimize "Speed"
    filter "configurations:Distribution"
        symbols "Off"
        optimize "Full"
        defines { "NDEBUG" }
    filter {}

local function output()
    targetdir("Bin/%{cfg.system}/" .. targetArch .. "/%{cfg.buildcfg}")
    objdir("Bin-Int/%{cfg.system}/" .. targetArch .. "/%{cfg.buildcfg}/%{prj.name}")
end

project "Raylib"
    kind "StaticLib"
    language "C"
    cdialect "C99"
    output()
    warnings "Off"
    includedirs { "Vendor/raylib/src", "Vendor/raylib/src/external/glfw/include" }
    defines { "PLATFORM_DESKTOP", "GRAPHICS_API_OPENGL_33", "_CRT_SECURE_NO_WARNINGS" }
    files { "Vendor/raylib/src/rcore.c", "Vendor/raylib/src/rshapes.c", "Vendor/raylib/src/rtextures.c", "Vendor/raylib/src/rtext.c", "Vendor/raylib/src/rmodels.c", "Vendor/raylib/src/utils.c", "Vendor/raylib/src/raudio.c", "Vendor/raylib/src/rglfw.c" }
    filter "system:linux"
        defines { "_GLFW_X11" }
        pic "On"
    filter { "system:macosx", "files:**/rglfw.c" }
        compileas "Objective-C"
    filter {}

local function cppProject()
    language "C++"
    cppdialect "C++20"
    output()
    warnings "Extra"
    includedirs { "include" }
    filter "system:windows"
        defines { "NOMINMAX", "_CRT_SECURE_NO_WARNINGS" }
        buildoptions { "/permissive-", "/utf-8" }
    filter {}
end

project "SnakeCore"
    kind "StaticLib"
    cppProject()
    files { "include/Core/**.h", "src/Core/**.cpp" }

project "SnakeGame"
    kind "ConsoleApp"
    cppProject()
    files { "include/App/**.h", "src/App/**.cpp", "src/main.cpp" }
    includedirs { "Vendor/raylib/src" }
    links { "SnakeCore" }
    dependson { "Raylib" }
    debugdir "%{cfg.targetdir}"
    postbuildcommands { '{COPYDIR} "%{wks.location}/../Assets" "%{cfg.targetdir}/Assets"' }
    filter "system:windows"
        -- Explicit library order avoids Win32 import stubs claiming Raylib's
        -- CloseWindow and PlaySound names before the static archive is searched.
        links { "%{cfg.targetdir}/Raylib.lib", "winmm", "gdi32", "opengl32", "user32", "shell32" }
    filter "system:linux"
        links { "Raylib", "GL", "m", "pthread", "dl", "rt", "X11" }
    filter "system:macosx"
        links { "Raylib", "Cocoa.framework", "OpenGL.framework", "IOKit.framework", "CoreVideo.framework", "CoreAudio.framework" }
    filter {}

project "SnakeTests"
    kind "ConsoleApp"
    cppProject()
    files { "Tests/**.cpp" }
    links { "SnakeCore" }
