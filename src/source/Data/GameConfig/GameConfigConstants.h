#pragma once

namespace CfgSections
{
    inline constexpr wchar_t CfgSectionWindow[]     = L"Window";
    inline constexpr wchar_t CfgSectionGraphics[]   = L"Graphics";
    inline constexpr wchar_t CfgSectionAudio[]      = L"Audio";
    inline constexpr wchar_t CfgSectionUI[]         = L"UI";
    inline constexpr wchar_t CfgSectionLogin[]      = L"LOGIN";
    inline constexpr wchar_t CfgSectionConnectionSettings[] = L"CONNECTION SETTINGS";
    inline constexpr wchar_t CfgSectionCamera[] = L"Camera";
    inline constexpr wchar_t CfgSectionRender[] = L"Render";
    inline constexpr wchar_t CfgSectionMinimap[] = L"Minimap";
}

namespace CfgKeys
{
    // Window
    inline constexpr wchar_t CfgKeyWidth[]      = L"Width";
    inline constexpr wchar_t CfgKeyHeight[]     = L"Height";
    inline constexpr wchar_t CfgKeyWindowed[]   = L"Windowed";

    // Audio — volume 0 = off, >0 = on (no separate Enabled flag).
    inline constexpr wchar_t CfgKeySoundVolume[]  = L"SoundVolume";
    inline constexpr wchar_t CfgKeyMusicVolume[] = L"MusicVolume";

    // Login
    inline constexpr wchar_t CfgKeyRememberMe[]        = L"RememberMe";
    inline constexpr wchar_t CfgKeySavePassword[]      = L"SavePassword";
    inline constexpr wchar_t CfgKeyLanguage[]          = L"Language";
    inline constexpr wchar_t CfgKeyEncryptedUsername[] = L"EncryptedUsername";
    inline constexpr wchar_t CfgKeyEncryptedPassword[] = L"EncryptedPassword";

    // Connection
    inline constexpr wchar_t CfgKeyServerIP[]   = L"ServerIP";
    inline constexpr wchar_t CfgKeyServerPort[] = L"ServerPort";

    // UI
    inline constexpr wchar_t CfgKeyUILocale[] = L"Locale";
    inline constexpr wchar_t CfgKeyFont[]     = L"Font";

    // Camera
    inline constexpr wchar_t CfgKeyZoom[] = L"Zoom";

    // Corner minimap (MOBA)
    inline constexpr wchar_t CfgKeyMinimapScale[]   = L"Scale";
    inline constexpr wchar_t CfgKeyMinimapOpacity[] = L"Opacity";
    inline constexpr wchar_t CfgKeyMinimapMarkers[] = L"MarkerScale";
    inline constexpr wchar_t CfgKeyMinimapCorner[]  = L"Corner";
    inline constexpr wchar_t CfgKeyMinimapDoors[]   = L"JungleDoors";
    inline constexpr wchar_t CfgKeyMinimapTotems[]  = L"Totems";
    inline constexpr wchar_t CfgKeyMinimapZoom[]    = L"Zoom";

    // Render
    // DXP-08: Core Profile GL context flip. 0 = compatibility (rollback), 1 = core.
    inline constexpr wchar_t CfgKeyCoreProfile[] = L"CoreProfile";
    // GLP-08: ceiling on the requested core-profile GL context version, e.g. "4.3". Empty
    // (default) tries the highest of {4.5, 4.3, 3.3} the driver will grant. Rollback path for a
    // driver that mishandles the descending attempt loop.
    inline constexpr wchar_t CfgKeyMaxGLVersion[] = L"MaxGLVersion";
    // Groups particle draws by texture so consecutive sprites merge into one IR batch instead
    // of one draw each. Only reorders runs whose result cannot depend on draw order; 0 keeps
    // the historical slot order. Opt-in until it has been visually checked on real effects.
    inline constexpr wchar_t CfgKeySortParticleDraws[] = L"SortParticleDraws";
}

namespace CfgDefaults
{
    inline constexpr int  CfgDefaultWindowWidth  = 1024;
    inline constexpr int  CfgDefaultWindowHeight = 768;
    inline constexpr bool CfgDefaultWindowed     = true;

    inline constexpr int  CfgDefaultMinimapScale   = 70;   // 1..130 (70 = 156 ref px: it fills the corner beside the action bar)
    inline constexpr int  CfgDefaultMinimapOpacity = 100;  // 20..100 %
    inline constexpr int  CfgDefaultMinimapMarkers = 100;  // 50..200 %
    inline constexpr int  CfgDefaultMinimapCorner  = 0;    // 0 = bottom-right, 1 = bottom-left, 2 = top-right
    inline constexpr bool CfgDefaultMinimapDoors   = true; // blue marks on the jungle entrances
    inline constexpr bool CfgDefaultMinimapTotems  = true; // coloured marks on the jungle totems
    inline constexpr int  CfgDefaultMinimapZoom    = 0;    // zoom level of the corner minimap: 0 = 1x, 1 = 1.6x, 2 = 2.2x

    inline constexpr int  CfgDefaultSoundVolume = 5;
    inline constexpr int  CfgDefaultMusicVolume = 5;

    inline constexpr bool CfgDefaultRememberMe = false;
    inline constexpr bool CfgDefaultSavePassword = false;
    inline constexpr wchar_t CfgDefaultLanguage[] = L"Eng";
    inline constexpr wchar_t CfgDefaultEncryptedUsername[] = L"";
    inline constexpr wchar_t CfgDefaultEncryptedPassword[] = L"";

    inline constexpr wchar_t CfgDefaultServerIP[] = L"127.127.127.127";
    inline constexpr int CfgDefaultServerPort = 44406;

    inline constexpr int CfgDefaultZoom = 1735;  // OrbitalCamera DEFAULT_RADIUS — matches Default-cam camera-to-Hero distance

    // I18N locale code; "en" is the default the resx generator falls back to.
    inline constexpr wchar_t CfgDefaultUILocale[] = L"en";

    // UI font family name. Empty = each platform's built-in default (Tahoma on
    // Windows, fontconfig "sans-serif" on Linux), so the look is unchanged until
    // the user picks a font. Any value is passed through as the GDI face name.
    inline constexpr wchar_t CfgDefaultFont[] = L"";

    // DXP-08 Stage G: flipped to default-on after DXP-08a/DXP-09 prerequisites were fixed and
    // soak-confirmed clean under CoreProfile=1 (2026-08-01). Set CoreProfile=0 in config.ini to
    // opt back into the compatibility-profile rollback path.
    inline constexpr bool CfgDefaultCoreProfile = true;

    // GLP-08: empty = no cap, try the highest core context available.
    inline constexpr wchar_t CfgDefaultMaxGLVersion[] = L"";

    // On by default (2026-12-09): with 60 characters it cuts the particle draw calls from 989 to 28. [Render] SortParticleDraws=0 restores the slot order.
    inline constexpr bool CfgDefaultSortParticleDraws = true;
}