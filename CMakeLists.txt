cmake_minimum_required(VERSION 3.16)
project(TBR C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_executable(TB
    TB++/TB.c
    TB++/ItemDatas.c
    TB++/Data.c
    TB++/Class.c
    TB++/TBAI.c
    TB++/Config.c
    TB++/shop.c
    TB++/ItemClass.c
    TB++/TBglobal.c
    TB++/GeneralFunctions.c
    TB++/Text.c
    TB++/MT.c
    TB++/TBfunc.c
    TB++/platform.c
    TB++/load.c
    TB++/save.c
    TB++/rank.c
    TB++/gamedata.c
)

if(MSVC)
    # ソースはUTF-8。実行時のコンソール表示は別途調整する。
    target_compile_options(TB PRIVATE /utf-8)
endif()

if(NOT WIN32)
    target_link_libraries(TB PRIVATE m)
endif()

option(TB_BUILD_TESTS "Build tests" OFF)
if(TB_BUILD_TESTS)
    enable_testing()
    add_executable(tb_tests
        tests/test_main.c
        TB++/Data.c TB++/Class.c TB++/TBAI.c TB++/Config.c TB++/shop.c
        TB++/ItemClass.c TB++/ItemDatas.c TB++/TBglobal.c
        TB++/GeneralFunctions.c TB++/Text.c TB++/MT.c TB++/TBfunc.c
        TB++/platform.c TB++/load.c TB++/save.c TB++/rank.c TB++/gamedata.c
    )
    if(MSVC)
        target_compile_options(tb_tests PRIVATE /utf-8)
    endif()
    if(NOT WIN32)
        target_link_libraries(tb_tests PRIVATE m)
    endif()
    add_test(NAME tb_tests COMMAND tb_tests)
endif()
