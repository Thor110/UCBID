add_executable(ucbid_tests
    test_main.cpp
    test_core.cpp
    test_sim.cpp
    test_record.cpp
    test_ui.cpp
    test_globe.cpp
    test_earth.cpp
    test_civic.cpp
    test_people.cpp
    test_rings.cpp
    test_architecture.cpp
    test_horizon.cpp
    test_meeting.cpp
    test_hazards.cpp
    test_demography.cpp
    test_research.cpp
    test_mining.cpp
    test_rockmass.cpp
    test_relief.cpp
    test_labour.cpp
    test_motions.cpp
    test_logo.cpp
    test_star.cpp
    test_orbit.cpp
    test_terrain.cpp
    test_planet_game.cpp test_programme.cpp)
target_link_libraries(ucbid_tests PRIVATE ucbid_ui ucbid_gen ucbid_civic ucbid_olap ucbid_planet ucbid_baker)
# The Earth anchor the tests read: the one in the source tree's data folder.
target_compile_definitions(ucbid_tests PRIVATE UCBID_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
ucbid_warnings(ucbid_tests)

# One CTest test per area, so a failure names its area.
foreach(area core planet sim civic record ui view baker earth pit people rings architecture horizon meeting hazards demography research power mining rockmass relief labour motions logo star orbit terrain worlds programme determinism)
    add_test(NAME ${area} COMMAND ucbid_tests ${area})
endforeach()
