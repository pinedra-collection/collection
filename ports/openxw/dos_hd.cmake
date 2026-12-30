# Hook the common VGA write primitive for glyphs, sprites, filled boxes,
# restores, radar blips, crosses and brackets, including local calls.
function(dos_patch file declarations before after)
    set(src "${xw}/src/xw_dos94/render/${file}.c")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${src}")
    file(READ "${src}" body)
    string(REPLACE "${before}" "${after}" updated "${body}")
    if(updated STREQUAL body)
        message(FATAL_ERROR "DOS ${file} hook changed: ${before}")
    endif()
    if(file STREQUAL "sweep_visibility")
        # Only the count is live when a mesh opens. Avoid zeroing 128
        # complete face/lighting stacks on every one of the 200 rows.
        string(REPLACE "memset(v->active, 0, sizeof v->active);" "" updated "${updated}")
        string(REPLACE "memset(v->mesh, 0, sizeof v->mesh);" "" updated "${updated}")
        string(REPLACE "ActiveMesh* state = &v->mesh[id];"
            "ActiveMesh* state = &v->mesh[id];
    if (dos_fast_visibility && !v->active[id]) state->count = 0;" updated "${updated}")
        string(REPLACE "static void draw_row(Visibility* v) {"
            "#include \"dos_visibility.h\"
static void draw_row(Visibility* v) {" updated "${updated}")
        string(REPLACE "int8_t saved = v->mask;"
            "if (dos_fast_visibility && simple_row(v,s)) goto restore_marks;
    ++dos_ordered_rows;
    memset(v->active, 0, sizeof v->active);
    if (!dos_fast_visibility) memset(v->mesh, 0, sizeof v->mesh);
    int8_t saved = v->mask;" updated "${updated}")
        string(REPLACE "for (unsigned i = 1; i <= Dos94_display->raster.numMarks; ++i) {"
            "restore_marks:
    for (unsigned i = 1; i <= Dos94_display->raster.numMarks; ++i) {" updated "${updated}")
        if(NOT updated MATCHES "simple_row" OR NOT updated MATCHES "state->count = 0")
            message(FATAL_ERROR "OpenXW visibility hook changed")
        endif()
        set_source_files_properties("${CMAKE_CURRENT_BINARY_DIR}/sweep_visibility.c"
            PROPERTIES INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}")
    endif()
    set(body "${updated}")
    file(CONFIGURE OUTPUT "${file}.c" CONTENT "${declarations}\n${body}" @ONLY)
    set_source_files_properties("${src}" PROPERTIES HEADER_FILE_ONLY TRUE)
    target_sources(openxw PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/${file}.c")
endfunction()

dos_patch(display "int dos_hd_changed(void);"
    "bool changed = !d->generation || memcmp(d->screen, d->published, sizeof d->screen)"
    "int event = dos_hd_changed();
    bool changed = !d->generation || (event<0 ? memcmp(d->screen,d->published,sizeof d->screen) : event)")
dos_patch(vga "void dos_hd_write(unsigned, unsigned);"
    "Dos94_display->screen[offset] = color"
    "dos_hd_write(offset, color)")
dos_patch(sweep_visibility "extern int dos_fast_visibility;
extern unsigned dos_sky_rows, dos_simple_rows, dos_ordered_rows;
int dos_hd_span(unsigned, unsigned, unsigned, unsigned, unsigned);
void dos_skip_span(unsigned);"
    "uint8_t material = r->backgroundColor"
    "if (dos_hd_span(v->row, v->start, end, v->current, v->current < 128 ? v->mesh[v->current].currentFace : 0)) {
        dos_skip_span(end - v->start);
        v->start = end;
        return;
    }
    uint8_t material = r->backgroundColor")
# Software fallback spans must consume precisely the same run lengths. A
# zero cache entry forces a repaint when a hull moves away or Classic resumes.
dos_patch(spans "" "static void cached_span"
    "void dos_skip_span(unsigned n) {
        consume_runs(n);
        if (n > 256) { append_run(n-256, 0); n = 256; }
        append_run(n, 0);
    }
    static void cached_span")
dos_patch(sky "int dos_hd_occluded(unsigned);"
    "if (Dos94_display->screen[offset] < background)"
    "if (dos_hd_occluded(offset) || Dos94_display->screen[offset] < background)")
target_sources(openxw PRIVATE dos_hd.c)
target_link_options(openxw PRIVATE "-Wl,--wrap=Dos94_Xw_updatescreen"
    "-Wl,--wrap=Dos94_TRACE2_drawface" "-Wl,--wrap=Dos94_XTRANS2_drawxtrans"
    "-Wl,--wrap=Dos94Display_Free" "-Wl,--wrap=FlightScreenshot_Capture"
    "-Wl,--wrap=Dos94_XTRANS2_outputGouraudSpan")
set_source_files_properties(dos_hd.c PROPERTIES INCLUDE_DIRECTORIES "${runtime}/include")

# Use OpenXW Modern's 4:3 layout and polygon triangulator directly. Linker
# section GC leaves the desktop buffer upload and shader passes out.
target_sources(openxw PRIVATE
    "${xw}/src/xw_remaster/render_math.c"
    "${xw}/src/xw_remaster/dos_mesh.c"
    "${xw}/src/xw_remaster/dos_triangulate.c")
