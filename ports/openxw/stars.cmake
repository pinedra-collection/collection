# The classic star loop writes individual pixels directly, without calling
# a drawing function. Tap only accepted writes in a private build copy.
set(sky "${xw}/src/xw/render/flight_starfield.c")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${sky}")
file(READ "${sky}" original)
set(write_star "*pixel = ((uint16_t*)starColors)[starIndex];")
string(REPLACE "${write_star}" "{ ${write_star} gl98_star(g_flightVpX + screenX, g_flightVpY + screenY,
            (float)(g_flightVpX + g_flightVpCenterX + scale * viewX),
            (float)((double)g_flightVpY + g_flightVpCenterY + g_projOffsetY + scale * viewY),
            *pixel, starIndex); }" patched "${original}")
if(patched STREQUAL original)
    message(FATAL_ERROR "OpenXW starfield pixel write changed")
endif()
file(CONFIGURE OUTPUT flight_starfield.c CONTENT
    "void gl98_star(int, int, float, float, unsigned, unsigned);\n${patched}" @ONLY)
set_source_files_properties("${sky}" PROPERTIES HEADER_FILE_ONLY TRUE)
target_sources(openxw PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/flight_starfield.c" stars.c)
target_link_options(openxw PRIVATE "-Wl,--wrap=FlightStarfield_Render")
set_source_files_properties(stars.c PROPERTIES INCLUDE_DIRECTORIES "${runtime}/include")
