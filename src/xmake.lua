add_rules("mode.debug", "mode.release")
set_toolchains("gcc")

-- Add include directory
add_includedirs("common", "command")

-- Define target
target("envman")
    set_kind("binary")
    add_files("main.c", "command/command.c")
