#!/usr/bin/env python
import os
import sys

env = SConscript("godot-cpp/SConstruct")

# For reference:
# - CCFLAGS are compilation flags shared between C and C++
# - CFLAGS are for C-specific compilation flags
# - CXXFLAGS are for C++-specific compilation flags
# - CPPFLAGS are for pre-processor flags
# - CPPDEFINES are for pre-processor defines
# - LINKFLAGS are for linking flags

# tweak this if you want to use different folders, or more folders, to store your source code in.
env.Append(CPPPATH=["src/"])
sources = Glob("src/*.cpp")

# --- Effect Engine library ---
env.Append(CPPPATH=["libs/effect_engine/include"])   # so #include "effect_engine/..." resolves
env.Append(LIBPATH=["libs/effect_engine"])           # where the .dylib/.so/.lib lives
env.Append(LIBS=["effect_engine_c"])                 # the name, WITHOUT "lib" prefix or extension

# macOS ONLY: required, not optional. Our .dylib's install-name is @rpath/…, and
# godot-cpp's macOS build adds NO rpath by default — so at load time @rpath resolves to
# nothing and Godot crashes on startup. This tells the extension "look for the .dylib in
# my own folder" (@loader_path = the binary's directory).
if env["platform"] == "macos":
    env.Append(LINKFLAGS=["-Wl,-rpath,@loader_path"])
elif env["platform"] == "linux":
    # same idea for Linux: find libeffect_engine_c.so next to the wrapper ($ORIGIN)
    env.Append(LINKFLAGS=["-Wl,-rpath,$$ORIGIN"])

if env["platform"] == "macos":
    fw_dir = "project/bin/libeffectengine.{}.{}.framework".format(env["platform"], env["target"])
    library = env.SharedLibrary(
        "{}/libeffectengine.{}.{}".format(fw_dir, env["platform"], env["target"]),
        source=sources,
    )
    # dependency dylib must sit next to the binary (@loader_path rpath resolves here)
    Default(env.Install(fw_dir, "libs/effect_engine/libeffect_engine_c.dylib"))
elif env["platform"] == "ios":
    if env["ios_simulator"]:
        library = env.StaticLibrary(
            "project/bin/libeffectengine.{}.{}.simulator.a".format(env["platform"], env["target"]),
            source=sources,
        )
    else:
        library = env.StaticLibrary(
            "project/bin/libeffectengine.{}.{}.a".format(env["platform"], env["target"]),
            source=sources,
        )
else:
    library = env.SharedLibrary(
        "project/bin/libeffectengine{}{}".format(env["suffix"], env["SHLIBSUFFIX"]),
        source=sources,
    )
    # ship the engine dependency next to the wrapper so the loader finds it
    if env["platform"] == "linux":
        Default(env.Install("project/bin", "libs/effect_engine/libeffect_engine_c.so"))
    elif env["platform"] == "windows":
        Default(env.Install("project/bin", "libs/effect_engine/effect_engine_c.dll"))

Default(library)
