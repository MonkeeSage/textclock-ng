find_package(Qt6 REQUIRED COMPONENTS Test)

qt_add_executable(tst_core tst_core.cpp)
target_link_libraries(tst_core PRIVATE textclock-core Qt6::Test)
textclock_set_warnings(tst_core)

add_test(NAME core COMMAND tst_core)
# Fixed locale so strftime/QLocale output is deterministic.
set_tests_properties(core PROPERTIES
    ENVIRONMENT "LC_ALL=C;LANG=C;TZ=UTC;QT_QPA_PLATFORM=offscreen")
