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

    FetchContent_MakeAvailable(tinycthread)

    set_target_properties(tinycthread PROPERTIES
            SKIP_LINTING ON
    )
endif()

add_library(KisoCore STATIC
        src/app.c
        include/kiso/app.h
)

if(TERMUX)
    find_library(AndroidLibM
            NAMES m
            PATHS /system/lib
            REQUIRED
    )
    target_link_libraries(KisoCore PUBLIC
            KisoShared
            ${tinycthread_TARGET}
            ${AndroidLibM}
    )
else()
    target_link_libraries(KisoCore PUBLIC
            KisoShared
            ${tinycthread_TARGET}
    )
endif()

target_include_directories(KisoCore PRIVATE
        src
)

target_include_directories(KisoCore PUBLIC
        include
)