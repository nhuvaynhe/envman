add_rules("mode.debug", "mode.release")
set_toolchains("gcc")

add_includedirs("include")

target("myapp")
    set_kind("binary")
    add_files("*.c")
    add_includedirs(".")
    add_links("ncurses")

    -- Enable static linking of ncurses
    add_defines("NCURSES_STATIC")