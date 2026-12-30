# Hook the pinned DX5 submission loop while both consecutive draws and
# the unscaled vertex buffers are still available for comparison.
function(pinedra_materials target)
    set(src "${a}/src/compat/d3d.c")
    set(dst "${CMAKE_CURRENT_BINARY_DIR}/material_d3d.c")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${src}")
    file(READ "${src}" code)
    foreach(key IN ITEMS
        "static int D3DCompat_RecordSceneDraws("
        "D3DFragmentUniform  fragment;"
        "Aeron_DrawIndexed(pass, draw->index_count, draw->first_index, draw->vertex_offset);")
        string(FIND "${code}" "${key}" match_at)
        if(match_at LESS 0)
            message(FATAL_ERROR "Review DX5 material hook: ${key}")
        endif()
    endforeach()
    string(REPLACE "static int D3DCompat_RecordSceneDraws("
        "#include \"material_pair.h\"\nstatic int D3DCompat_RecordSceneDraws(" code "${code}")
    string(REPLACE "D3DFragmentUniform  fragment;" [=[D3DFragmentUniform  fragment;
        const D3DSceneDraw *light = NULL;
        if (i + 1 < segment->draw_count && MaterialPair(pass, segment, draw)) {
            light = draw;
            draw = &segment->draws[++i];
        }]=] code "${code}")
    string(REPLACE "Aeron_DrawIndexed(pass, draw->index_count, draw->first_index, draw->vertex_offset);"
        [=[if (light)
            MaterialDraw(pass, light->texture, light->sampler, draw->index_count,
                         draw->first_index, draw->vertex_offset);
        else
            Aeron_DrawIndexed(pass, draw->index_count, draw->first_index, draw->vertex_offset);]=] code "${code}")
    file(CONFIGURE OUTPUT "${dst}" CONTENT "${code}" @ONLY)
    set_source_files_properties("${src}" PROPERTIES HEADER_FILE_ONLY TRUE)
    set_source_files_properties("${dst}" PROPERTIES INCLUDE_DIRECTORIES
        "${a}/src/compat;${CMAKE_CURRENT_SOURCE_DIR}")
    target_sources(${target} PRIVATE "${dst}")
endfunction()
