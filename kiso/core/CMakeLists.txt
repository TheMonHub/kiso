include(FetchContent)

if (WIN32)
    set(tinycthread_TARGET tinycthread)
    FetchContent_Declare(
            tinycthread
            GIT_REPOSITORY https://github.com/tinycthread/tinycthread.git
            GIT_TAG        master
    )

    set(TINYCTHREAD_DISABLE_TESTS ON CACHE BOOL "Disable TinyCThread unit tests" FORCE)
    set(TINYCTHREAD_INSTALL OFF CACHE BOOL "Install a static library for TinyCThread" FORCE)
    set(CMAKE_POLICY_VERSION_MINIMUM 3.10)

    FetchContent_MakeAvailable(tinycthread)

    set_target_properties(tinycthread PROPERTIES
            SKIP_LINTING ON
    )
endif()

add_library(KisoCore STATIC
        src/app.c
        include/kiso/app.h
)

target_link_libraries(KisoCore PUBLIC
        KisoShared
        ${tinycthread_TARGET}
)

target_include_directories(KisoCore PRIVATE
        src
)

target_include_directories(KisoCore PUBLIC
        include
)