#include "rs3d_platform.h"
#include "rs3d_decls.h"

bool __cdecl FUN_00573d40(void) { return 0; }
void __cdecl FettMain_StartupFett(void) { exit(6); }
IDirectInputEffect ** __stdcall IFCreateEffects(void *project, char *effect_name, int *num_effects) { return 0; }
void * __stdcall IFLoadProjectFile(char *file_name, LPDIRECTINPUTDEVICE2A device) { return NULL; }
BOOL __stdcall IFReleaseEffects(void *project, IDirectInputEffect **effects) { return 0; }
BOOL __stdcall IFReleaseProject(void *project) { return 0; }
LSTATUS __stdcall RegCloseKey(HKEY hKey) { return 0; }
LSTATUS __stdcall RegOpenKeyExA(HKEY hKey, LPCSTR lpSubKey, DWORD ulOptions, REGSAM samDesired, PHKEY phkResult) { return 2; }
LSTATUS __stdcall RegQueryValueExA(HKEY hKey, LPCSTR lpValueName, LPDWORD lpReserved, LPDWORD lpType, LPBYTE lpData, LPDWORD lpcbData) { return 2; }

int __mb_cur_max=2;
int __cdecl _isctype(int c, int mask) { return (c>=48 && c<=57) || ((mask&128) && ((c|32)>=97 && (c|32)<=102)); }
ushort *_pctype;
void __cdecl audio_InitListener(void) {  }
void __cdecl audio_LoadSndFiles(void) {  }
void __cdecl audio_ResetListener(void) {  }
void __cdecl audio_UpdateListener(float dt) {  }
float __cdecl controller_GetDemoFrameTime(float dt) { return dt; }

void __cdecl controller_InitLevel(void) {  }
bool __cdecl controller_IsAxisActive(control_device device, axisfn fn) { return 0; }
int __cdecl controller_IsJoystickButtonPressed(int player, uint button) { return 0; }

void __cdecl controller_LoadDemo(int demo) {  }

bool __fastcall gsys_GetCPUInfo(gsys_cpuinfo *info) { return 0; }
byte gsys_GetTVType(void) { return 0; }
bool __cdecl gsys_ReadInput(void) { return 0; }
bool __fastcall gsys_SetInputBuffer(uchar device, void *buffer) { return 0; }
void __cdecl gsys_StopAllFFEffects(void) {  }

bool __cdecl hal_DisableBorders(void) { return 1; }

bool __fastcall hal_EnableClear(bool on) { return 1; }
bool __fastcall hal_EnableColorClear(bool on) { return 1; }
bool __fastcall hal_EnableDepthClear(bool on) { return 1; }
bool __fastcall hal_EnableFog(bool on) { return 1; }
bool __cdecl hal_EndFrame(void) { return 1; }
bool __cdecl hal_FlushLists(void) { return 1; }
uint __cdecl hal_GetCardType(void) { return 0; }
bool __fastcall hal_GrabScreen(uchar **pixels, ushort *width, ushort *height, uchar *bpp) { return 1; }
bool __fastcall hal_SetBorders(uchar unused, ushort left, ushort top, ushort right, ushort bottom, uchar r, uchar g, uchar b) { return 1; }
bool __fastcall hal_SetClearColor(uchar r, uchar g, uchar b) { return 1; }
bool __fastcall hal_SetClearRects(hal_rect_list *rects) { return 1; }
bool __fastcall hal_SetDitherMode(uchar mode) { return 1; }

bool __fastcall hal_Uncache(hal_mesh *mesh) { return 1; }
void __cdecl hal_WaitIdle(void) {  }
bool __fastcall hal_d3d_ConvertPalette(hal_rgb *dst, hal_rgb *src, uchar first, ushort count, uchar alpha, hal_rgba *colorkey) { return 1; }
bool __fastcall hal_d3d_ConvertTexture(void *dest, ushort tex_id, void **data, hal_rgb *palette, uchar alpha_shift, hal_rgba *colorkey) { return 1; }
bool __fastcall hal_d3d_CyclePalette(ushort pal_id, uchar first, ushort count, char step) { return 1; }

void __fastcall hal_d3d_GetTexAnimInfo(ushort tex_id, hal_texanim_info *info) { info->size=65536; info->format=3; info->allocated=0; info->handle=tex_id; }
void __fastcall hal_d3d_GetTexForm(ushort tex_id, hal_texform *form) { memset(form,0,sizeof *form); }
ushort __fastcall hal_d3d_GetTexturePalette(ushort tex_id) { return 65535; }
void __fastcall hal_d3d_SetTexAnimFrame(hal_texanim_info *info, void *frame) {  }
bool __fastcall hal_glide_ConvertPalette(uchar *pal, ushort format, uchar *src, byte first, int count, byte has_alpha, hal_rgba *colorkey) { return 1; }
void __fastcall hal_glide_ConvertTexture(void *dest, ushort tex_id, void **data, void *palette, uchar alpha_shift, hal_rgba *colorkey) {  }
ushort __fastcall hal_glide_CreateTexture(ushort tex_id, hal_tex_info *tex, hal_rgb *palette, ushort width, ushort height, ushort format, uchar num_mipmaps, uchar alpha_shift, hal_rgba *colorkey, char *name) { return 0; }
bool __fastcall hal_glide_CyclePalette(ushort pal_id, uchar first, ushort count, char step) { return 1; }
void __fastcall hal_glide_DeleteTexture(ushort tex_id) {  }
void __fastcall hal_glide_GetTexAnimInfo(ushort tex_id, hal_texanim_info *info) {  }
void __fastcall hal_glide_GetTexForm(ushort tex_id, hal_texform *form) {  }
ushort __fastcall hal_glide_GetTexturePalette(ushort tex_id) { return 0; }
void __fastcall hal_glide_GetTextureSize(ushort tex_id, ushort *width, ushort *height) {  }
bool __fastcall hal_glide_IsTextureFormat(ushort tex_id, ushort format) { return 1; }
void __fastcall hal_glide_SetTexAnimFrame(hal_texanim_info *info, void *frame) {  }
void __cdecl log_printf(char *format, ...) {  }
void __cdecl sm_AddActivity(int value) {  }
void __cdecl sm_FadeOut(float seconds) {  }
bool __cdecl sm_Init(void) { return 0; }
bool __cdecl sm_LoadLevel(void) { return 0; }
void __cdecl sm_NotifyPlayerHit(int arg1, int arg2) {  }
void __cdecl sm_PlayJingle(int jingle) {  }
void __cdecl sm_PlayJingleSong(ushort group, ushort song, int unused3, int unused4) {  }
bool __cdecl sm_RestartLevelSong(void) { return 0; }
bool __cdecl sm_SetBoxInfo(songmgr_box_request *request) { return 0; }
void __cdecl sm_SetMusic(char *box_name, int which) {  }
void __cdecl sm_SetMusicNow(char *box_name, int which) {  }
void __cdecl sm_Update(float dt) {  }

void __fastcall sndFXAssignVolGroup2FXId(ushort fid, byte vGroup) {  }

void __fastcall sndMasterVolume(uchar volume, uint time, byte music, byte sfx) {  }
void __fastcall sndMono(byte mono) {  }
void __fastcall sndPauseVolume(uchar volume, uint time, uchar vGroup) {  }

void __fastcall sndVolume(uchar volume, ushort time, uchar volgroup) {  }

DWORD __stdcall timeGetTime(void) { return 0; }
