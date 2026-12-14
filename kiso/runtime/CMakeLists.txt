add_executable(KisoRuntime
        src/main.c
)

target_link_libraries(KisoRuntime PRIVATE
        KisoCore
)

target_include_directories(KisoRuntime PRIVATE
        src
)
