add_executable(ucbid_tests
    test_main.cpp
    test_core.cpp
    test_sim.cpp
    test_record.cpp
    test_ui.cpp
    test_globe.cpp)
target_link_libraries(ucbid_tests PRIVATE ucbid_ui ucbid_gen ucbid_civic ucbid_olap ucbid_planet)
ucbid_warnings(ucbid_tests)

# One CTest test per area, so a failure names its area.
foreach(area core planet sim record ui view determinism)
    add_test(NAME ${area} COMMAND ucbid_tests ${area})
endforeach()
