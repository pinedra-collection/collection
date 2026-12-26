# Allow the test runner to enter the normal simulator directly without
# automating pilot creation or editing any installation or pilot data.
set(shell "${xw}/src/xw_runtime/runtime/shell_flight_task.c")
file(READ "${shell}" task)
string(REPLACE "XwShellSceneId flightScene = XwFrontend_Result();"
    "XwShellSceneId flightScene = getenv(\"XW_TRAIN\") && state->missionType == XW_SCENE_EXIT_SHELL ? XW_SCENE_FLIGHT_PROVING_GROUNDS : XwFrontend_Result();" task "${task}")
string(REPLACE "ShellFlight_Initialize();" "ShellFlight_Initialize();
    if (getenv(\"XW_TRAIN\")) {
        srand(1); // Reproduce the same backdrop for renderer comparisons.
        state->phase = SHELL_FLIGHT_AFTER_FRONTEND;
        strcpy(g_RegisterShellPilot.name, \"TEST\");
        strcpy(g_shellMissionName, \"LEVEL1\");
        shipext_Set_Train_Ship(0);
        shipext_Set_Train_Level(0);
    }" task "${task}")
# Re-enter mission selection after H in the switch test, omitting only
# the debrief and pilot picker. Use the normal unpin and prepare paths.
if(XW_DRIVER)
    string(REPLACE "strcpy(g_RegisterShellPilot.name, \"TEST\");"
        "strcpy(g_RegisterShellPilot.name, \"TEST\");
        if (getenv(\"XW_MENU_TEST\"))
            shipext_Revive_Pilot(\"TEST.PLT\", SHIPEXT_CREATE_PILOT);" task "${task}")
    string(REPLACE "state->phase = SHELL_FLIGHT_FRONTEND;\n\t}"
        "state->phase = SHELL_FLIGHT_FRONTEND;
        if (getenv(\"XW_MENU_TEST\") && !strcmp(getenv(\"XW_MENU_TEST\"), \"switch\")) {
            XwFlightMode_ReleaseMission();
            state->missionType = XW_SCENE_EXIT_SHELL;
            state->phase = SHELL_FLIGHT_AFTER_FRONTEND;
            strcpy(g_shellMissionName, \"LEVEL1\");
            shipext_Set_Train_Ship(0);
            shipext_Set_Train_Level(0);
        }
	}" task "${task}")
endif()
file(CONFIGURE OUTPUT shell_flight_task.c CONTENT "${task}" @ONLY)
set_source_files_properties("${shell}" PROPERTIES HEADER_FILE_ONLY TRUE)
target_sources(openxw PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/shell_flight_task.c")
