# Both frontends and flight use the same writable-file registry. Redirect
# truncating pilot opens there and commit on close, including Landru's closes.
set(storage_dir "${xw}/src/xw_runtime/storage")
set(storage_src "${storage_dir}/storage.c")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${storage_src}")
file(READ "${storage_src}" storage_code)
function(storage_replace before after)
    string(REPLACE "${before}" "${after}" updated "${storage_code}")
    if(updated STREQUAL storage_code)
        message(FATAL_ERROR "OpenXW pilot storage hook changed: ${before}")
    endif()
    set(storage_code "${updated}" PARENT_SCOPE)
endfunction()

storage_replace("struct WritableFile* next;" "struct WritableFile* next; int staged;")
storage_replace("if (!AeronVfs_Open(XwStorage_RootVfs(root), root, g_lastPath, open_mode, &file)) {" [=[
    char temporary[XW_PATH_CAPACITY];
    const char *target = g_lastPath;
    if (record) {
        record->staged = root == AERON_VFS_ROOT_USER && open_mode == AERON_VFS_WRITE &&
                         XwStorage_Extension(g_lastPath, ".plt");
        if (record->staged) {
            for (WritableFile *w = g_writableFiles; w; w = w->next)
                if (w->staged && XwStorage_Equals(w->path, g_lastPath)) {
                    free(record);
                    return NULL;
                }
            if (snprintf(temporary, sizeof temporary, "%s.tmp", g_lastPath) >= (int)sizeof temporary) {
                free(record);
                return NULL;
            }
            target = temporary;
        }
    }
    if (!AeronVfs_Open(XwStorage_RootVfs(root), root, target, open_mode, &file)) {]=])
# Never let flight's error cleanup remove the previous, still valid pilot.
storage_replace("strcpy(path, record->path);" "strcpy(path, record->path); if (record->staged) remove_on_error = 0;")
string(APPEND storage_code [=[

#include "xw/frontend/register.h"
int XwFile_CloseDirect(AeronFile *stream);
int XwFile_Close(AeronFile *stream)
{
    for (WritableFile *w = g_writableFiles; w; w = w->next) {
        if (w->file != stream || !w->staged) continue;
        char path[XW_PATH_CAPACITY], temporary[XW_PATH_CAPACITY + 4];
        strcpy(path, w->path);
        snprintf(temporary, sizeof temporary, "%s.tmp", path);
        // Same four layouts as XwPilot_Read, including briefing's double record.
        const int64_t n = AeronVfs_Tell(stream), size = sizeof(REGISTER_PilotFileRecord);
        int valid = (n == size || n == size + 1 || n == 2 * size || n == 2 * (size + 1)) &&
                    !AeronVfs_HasError(stream) && AeronVfs_Flush(stream);
        if (!XwFile_CloseDirect(stream) && valid &&
            AeronVfs_Rename(g_vfs, AERON_VFS_ROOT_USER, temporary, path))
            return 0;
        AeronVfs_Remove(g_vfs, AERON_VFS_ROOT_USER, temporary);
        Aeron_LogError("xw.files", "Could not save pilot %s", path);
        return EOF;
    }
    return XwFile_CloseDirect(stream);
}
]=])
set_source_files_properties("${storage_dir}/file_io.c" PROPERTIES COMPILE_DEFINITIONS XwFile_Close=XwFile_CloseDirect)
file(CONFIGURE OUTPUT storage.c CONTENT "${storage_code}" @ONLY)
set_source_files_properties("${storage_src}" PROPERTIES HEADER_FILE_ONLY TRUE)
target_sources(openxw PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/storage.c")
