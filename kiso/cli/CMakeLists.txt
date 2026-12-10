find_package(PkgConfig REQUIRED)
pkg_check_modules(Shaderc REQUIRED IMPORTED_TARGET shaderc_combined)

add_executable(KisoCli
        src/main.c
        src/new_cmd_callback.h
        src/run_cmd_callback.h
        src/pack_cmd_callback.h
)

set_target_properties(KisoCli PROPERTIES OUTPUT_NAME "kiso")

include(GNUInstallDirs)
install(TARGETS KisoCli
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if (TERMUX)
    find_library(AndroidLibM
          NAMES m
          PATHS /system/lib
          REQUIRED
)

    target_link_libraries(KisoCli PRIVATE
          KisoCore
          args
          PkgConfig::Shaderc
          ${AndroidLibM}
)
else()
    target_link_libraries(KisoCli PRIVATE
          KisoCore
          args
          PkgConfig::Shaderc
)
endif()

target_include_directories(KisoCli PRIVATE
        src
)
