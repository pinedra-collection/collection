# The Windows and floppy builds use the SDL device rate for the entire
# output bus. Keep the original mixer and engine submodules unmodified.
set(gamesnd "${xw}/src/xw_dos94/audio/gamesnd.c")
set(mixer "${a}/src/audio.c")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${gamesnd}" "${mixer}")
file(READ "${gamesnd}" sound)
foreach(call ".outputSampleRate = 44100" "XwAudioOutput_Start(44100,")
    string(FIND "${sound}" "${call}" found)
    if(found EQUAL -1)
        message(FATAL_ERROR "OpenXW iMUSE output rate changed")
    endif()
    string(REPLACE "44100" "48000" updated "${call}")
    string(REPLACE "${call}" "${updated}" sound "${sound}")
endforeach()
file(CONFIGURE OUTPUT gamesnd.c CONTENT "${sound}" @ONLY)
set_source_files_properties("${gamesnd}" PROPERTIES HEADER_FILE_ONLY TRUE)
target_sources(openxw PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/gamesnd.c")

set_source_files_properties("${xw}/src/imuse/wave_renderer.c" TARGET_DIRECTORY imuse
    PROPERTIES HEADER_FILE_ONLY TRUE)
target_sources(imuse PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/wave48.c")

# Keep the stream lock, clock, underrun and producer wakeup logic upstream.
file(READ "${mixer}" audio)
set(loop "Aeron_AudioStreamUpdateAudibleLocked(stream, SDL_GetTicksNS());\n\tfor (int i = 0; i < frames; ++i)")
set(fast "Aeron_AudioStreamUpdateAudibleLocked(stream, SDL_GetTicksNS());
    if (stream->rate == AERON_AUDIO_DEVICE_RATE && stream->channels == 2 &&
        stream->bits == 16 && stream->read_position == floor(stream->read_position)) {
        mixed = mix_stereo48(g_audio.mix, frames, (const int16_t *)stream->pcm, stream->capacity_frames,
                             (uint64_t)stream->read_position, stream->write_frame, stream->gain);
        stream->read_position += mixed;
    } else for (int i = 0; i < frames; ++i)")
string(REPLACE "${loop}" "${fast}" patched "${audio}")
if(patched STREQUAL audio)
    message(FATAL_ERROR "Aeron audio stream loop changed")
endif()
file(CONFIGURE OUTPUT mixer48.inc CONTENT "${patched}" @ONLY)
set_property(SOURCE audio.c APPEND PROPERTY INCLUDE_DIRECTORIES "${CMAKE_CURRENT_BINARY_DIR}")
set_property(SOURCE audio.c APPEND PROPERTY COMPILE_DEFINITIONS XW_AUDIO48)

add_executable(test_audio48 EXCLUDE_FROM_ALL test_audio48.c)
target_compile_options(test_audio48 PRIVATE -UNDEBUG -ffp-contract=off)
target_include_directories(test_audio48 PRIVATE "${xw}/src/imuse")
target_link_libraries(test_audio48 PRIVATE imuse m pthread atomic)

# The 1993 AdLib backend writes only 8-bit register addresses. Compile
# a private nine-channel generator for it, retaining the full OPL3 chip
# clock, buffered writes and noise sequence. FM4 still links the original.
set(opldir "${xw}/src/imuse/third_party/nuked-opl3-fast")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${opldir}/opl3.c")
file(READ "${opldir}/opl3.c" opl)
set(upper "for (ii = 9; ii < 18; ii++)
        {
            OPL3_ProcessChannelSlots(&chip->channel[ii], 0, write_gen);
        }")
string(REPLACE "${upper}" "" bank "${opl}")
string(REPLACE "for (ii = 0; ii < 18; ii++)" "for (ii = 0; ii < 9; ii++)" adlib "${bank}")
if(bank STREQUAL opl OR adlib STREQUAL bank)
    message(FATAL_ERROR "Nuked OPL3 channel loops changed")
endif()
file(CONFIGURE OUTPUT opl2.inc CONTENT "${adlib}" @ONLY)
set(opl2 "${CMAKE_CURRENT_SOURCE_DIR}/opl2_stereo.c")
set_property(SOURCE "${opl2}" TARGET_DIRECTORY nuked_opl3_fast
    APPEND PROPERTY INCLUDE_DIRECTORIES "${CMAKE_CURRENT_BINARY_DIR}")
target_sources(nuked_opl3_fast PRIVATE "${opl2}")
foreach(fn Generate Generate4Ch Generate4ChResampled GenerateResampled GenerateStream
           Generate4ChStream WriteReg WriteRegBuffered Reset)
    set_property(SOURCE "${opl2}" TARGET_DIRECTORY nuked_opl3_fast
        APPEND PROPERTY COMPILE_DEFINITIONS "OPL3_${fn}=XwOPL2_${fn}")
endforeach()
set_property(SOURCE "${xw}/src/imuse/midi_xwing_adlib.c" TARGET_DIRECTORY imuse
    APPEND PROPERTY COMPILE_DEFINITIONS OPL3_GenerateResampled=XwOPL2_GenerateStereo)
target_include_directories(test_audio48 PRIVATE "${opldir}")
