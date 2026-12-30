# Preserve the recovered resolver as the fallback for every miss. This copy
# is compiled in place of the pinned render_assets.c in the MiSTer target.
set(registry "${xw}/src/xw_runtime/snapshot/render_assets.c")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${registry}")
file(READ "${registry}" registry_code)
function(registry_replace before after)
    string(REPLACE "${before}" "${after}" updated "${registry_code}")
    if(updated STREQUAL registry_code)
        message(FATAL_ERROR "OpenXW asset lookup hook changed: ${before}")
    endif()
    set(registry_code "${updated}" PARENT_SCOPE)
endfunction()

registry_replace("static Source* Find(XwRenderAssetId id) {" [=[
static Source* FindSlow(XwRenderAssetId id);
static Source* Find(XwRenderAssetId id) {
    // Slots have static storage. Collected and reused slots change their id.
    // Retired sources must remain reachable until the last release.
    static Source* recent[XW_RENDER_SOURCE_CAPACITY];
    if (!id) return NULL;
    Source** hit = &recent[id % XW_RENDER_SOURCE_CAPACITY];
    if (!*hit || (*hit)->view.id != id) *hit = FindSlow(id);
#ifdef XW_VALIDATE_LOOKUPS
    if (*hit != FindSlow(id)) abort();
#endif
    return *hit;
}

// The original resolver chooses the first live matching slot. Invalidate
// positive and negative entries whenever a handle can change ownership.
static unsigned handle_generation;
static Source* FindSlow(XwRenderAssetId id) {]=])
registry_replace("s->live = true;" "s->live = true; ++handle_generation;")
registry_replace("s->live = false;" "s->live = false; ++handle_generation;")
registry_replace("next_id = 1;" "next_id = 1; ++handle_generation;")
registry_replace("XwRenderAssetId XwRenderAssets_HandleId(uint16_t handle) {" [=[
static XwRenderAssetId ResolveHandle(uint16_t handle);
XwRenderAssetId XwRenderAssets_HandleId(uint16_t handle) {
    typedef struct { unsigned generation; uint16_t handle; XwRenderAssetId id; } Entry;
    static Entry slots[1024];
    if (!handle) return 0;
    Entry* e = &slots[handle % 1024];
    if (e->generation != handle_generation || e->handle != handle)
        *e = (Entry){handle_generation, handle, ResolveHandle(handle)};
#ifdef XW_VALIDATE_LOOKUPS
    if (e->id != ResolveHandle(handle)) abort();
#endif
    return e->id;
}
static XwRenderAssetId ResolveHandle(uint16_t handle) {]=])
registry_replace("const char* tail = strrchr(s->view.path, '/');" [=[if (!s->live || s->view.flight_version != version || s->view.kind != kind) continue;
        const char* tail = strrchr(s->view.path, '/');]=])
registry_replace("if (s->live && s->view.flight_version == version && s->view.kind == kind &&" "if (")
registry_replace("XwRenderAssetId id = active ? current_set : 0;" [=[XwRenderAssetId id = active ? current_set : 0;
    if (out->flight_assets == id) return;]=])

# Animation data and model assignments can change independently. Retain the
# per-tick binding checks but avoid searching every word of every sequence.
registry_replace([=[for (unsigned first = 0; first < a->count; ++first)
				if (g_modelTypeTable[type].animationFrames == a->words + first) {
					BindAnimation(type, id, first, a->count - first);
					break;
				}]=] [=[const uintptr_t delta = (uintptr_t)g_modelTypeTable[type].animationFrames - (uintptr_t)a->words;
            if (delta < a->count * sizeof(*a->words) && delta % sizeof(*a->words) == 0) {
                unsigned first = delta / sizeof(*a->words);
                BindAnimation(type, id, first, a->count - first);
            }]=])

file(CONFIGURE OUTPUT render_assets.c CONTENT "${registry_code}" @ONLY)
set_source_files_properties("${registry}" PROPERTIES HEADER_FILE_ONLY TRUE)
target_sources(openxw PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/render_assets.c")

if(XW_DRIVER)
    set_property(SOURCE "${CMAKE_CURRENT_BINARY_DIR}/render_assets.c" APPEND PROPERTY COMPILE_DEFINITIONS XW_VALIDATE_LOOKUPS)
endif()
