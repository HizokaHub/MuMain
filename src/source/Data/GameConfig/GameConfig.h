#pragma once

#include <filesystem>
#include <string>
#include <vector>
#include "Core/Platform/WinCompat.h"

class GameConfig
{
public:
    static GameConfig& GetInstance();

    void Load();
    void Save();

    // Window
    int  GetWindowWidth()  const { return m_windowWidth; }
    int  GetWindowHeight() const { return m_windowHeight; }
    bool GetWindowMode()   const { return m_windowMode; }

    void SetWindowSize(int width, int height);
    void SetWindowMode(bool windowed);

    // Audio — volume 0 = off, >0 = on. No separate Enabled flag.
    int  GetSoundVolume()  const { return m_soundVolume; }
    int  GetMusicVolume()  const { return m_musicVolume; }

    void SetSoundVolume(int level);
    void SetMusicVolume(int level);

    // Login
    bool GetRememberMe() const { return m_rememberMe; }
    void SetRememberMe(bool remember);

    // Whether the password (not just the username) may be persisted. Off by
    // default: "remember me" saves only the username unless the player opts in
    // on a machine they trust.
    bool GetSavePassword() const { return m_savePassword; }
    void SetSavePassword(bool save);

    // Drops the saved username and password from config.ini and revokes the
    // save-password consent. Used when the player edits the credentials.
    void ClearCredentials();

    std::wstring GetLanguageSelection() const { return m_languageSelection; }
    void SetLanguageSelection(const std::wstring& lang);

    void SetEncryptedUsername(const std::wstring& encryptedUsername);
    std::wstring GetEncryptedUsername() const { return m_encryptedUsername; }

    void SetEncryptedPassword(const std::wstring& encryptedPassword);
    std::wstring GetEncryptedPassword() const { return m_encryptedPassword; }

    // Connection
    std::wstring GetServerIP() const { return m_serverIP; }
    int GetServerPort() const { return m_serverPort; }

    void SetServerIP(const std::wstring& ip);
    void SetServerPort(int port);

    // UI — I18N locale code ("en", "de", ...) for the typed translation
    // accessors. Distinct from GetLanguageSelection above, which is the
    // legacy "Eng"/"Por"/"Spn" data-dir prefix used by .bmd asset loaders.
    std::wstring GetUILocale() const { return m_uiLocale; }
    void SetUILocale(const std::wstring& locale);

    // UI font family name (GDI face name). Empty = platform default.
    std::wstring GetFontSelection() const { return m_fontSelection; }
    void SetFontSelection(const std::wstring& font);
    // MOBA text size (0 small, 1 normal, 2 large, 3 huge); scales the MOBA panels' fonts (World/Moba, UI::Moba::Draw).
    int  GetMobaFontSize() const { return m_mobaFontSize; }
    void SetMobaFontSize(int size) { m_mobaFontSize = (size < 0) ? 0 : (size > 3 ? 3 : size); }

    // Other players' equipment drawn as +13 at most (Render::Effects::ReducedEquipment).
    bool GetReducedEffects() const { return m_reducedEffects; }
    void SetReducedEffects(bool v) { m_reducedEffects = v; }

    // Automatic crowd mode (Render::Effects::CrowdMode): with many players on screen the ones far from the view get a cheaper picture.
    // On by default; [UI] AutoCrowdMode=0 in the config file turns it off.
    bool GetAutoCrowdMode() const { return m_autoCrowdMode; }

    // Chat commands - the favourites and the named templates of the command
    // window. They belong to the installation, not to a character.
    // A template is stored as "name|command|value|value|...".
    const std::vector<std::wstring>& GetChatCommandFavourites() const { return m_chatCommandFavourites; }
    void SetChatCommandFavourites(const std::vector<std::wstring>& favourites);

    const std::vector<std::wstring>& GetChatCommandTemplates() const { return m_chatCommandTemplates; }
    void SetChatCommandTemplates(const std::vector<std::wstring>& templates);

    // Camera
    int GetZoom() const { return m_zoom; }
    void SetZoom(int zoom);

    // Corner minimap (MOBA). Values are clamped on read and on write.
    int GetMinimapScale() const   { return m_minimapScale; }    // 0 (hidden) .. 130
    int GetMinimapOpacity() const { return m_minimapOpacity; }  // 20..100
    int GetMinimapMarkers() const { return m_minimapMarkers; }  // 50..200
    int GetMinimapCorner() const  { return m_minimapCorner; }   // 0..2
    void SetMinimapScale(int v);
    void SetMinimapOpacity(int v);
    void SetMinimapMarkers(int v);
    void SetMinimapCorner(int v);
    bool GetMinimapDoors() const { return m_minimapDoors; }     // jungle entrances on the minimap
    void SetMinimapDoors(bool v) { m_minimapDoors = v; }
    bool GetMinimapTotems() const { return m_minimapTotems; }   // jungle totems on the minimap
    void SetMinimapTotems(bool v) { m_minimapTotems = v; }
    int GetMinimapZoom() const { return m_minimapZoom; }         // zoom level 0..2 (mouse wheel over the minimap)
    void SetMinimapZoom(int v) { m_minimapZoom = v < 0 ? 0 : (v > 2 ? 2 : v); }
    void ResetMinimap();

    // Helpers
    static std::wstring BinaryToHex(const BYTE* data, DWORD size);
    static std::vector<BYTE> HexToBinary(const std::wstring& hex);

    void DecryptCredentials(wchar_t* outUser, wchar_t* outPass, size_t userBufSize, size_t passBufSize);
    void EncryptAndSaveCredentials(const wchar_t* user, const wchar_t* pass);

private:
    GameConfig();
    GameConfig(const GameConfig&) = delete;
    GameConfig& operator=(const GameConfig&) = delete;

    std::filesystem::path m_configPath;

    int  m_windowWidth;
    int  m_windowHeight;
    bool m_windowMode;

    int  m_soundVolume;
    int  m_musicVolume;

    std::vector<std::wstring> m_chatCommandFavourites;
    std::vector<std::wstring> m_chatCommandTemplates;

    bool m_rememberMe;
    bool m_savePassword;
    std::wstring m_languageSelection;
    std::wstring m_encryptedUsername;
    std::wstring m_encryptedPassword;

    std::wstring m_serverIP;
    int m_serverPort;

    std::wstring m_uiLocale;
    std::wstring m_fontSelection;
    int m_mobaFontSize = 1;
    bool m_reducedEffects = false;
    bool m_autoCrowdMode = true;

    int m_zoom;

    int m_minimapScale;
    int m_minimapOpacity;
    int m_minimapMarkers;
    int m_minimapCorner;
    bool m_minimapDoors;
    bool m_minimapTotems;
    int m_minimapZoom;

    int ReadInt(const wchar_t* section, const wchar_t* key, int defaultValue);
    void WriteInt(const wchar_t* section, const wchar_t* key, int value);

    bool ReadBool(const wchar_t* section, const wchar_t* key, bool defaultValue);
    void WriteBool(const wchar_t* section, const wchar_t* key, bool value);

    std::vector<std::wstring> ReadStringList(const wchar_t* section, const wchar_t* keyPrefix);
    void WriteStringList(const wchar_t* section, const wchar_t* keyPrefix, const std::vector<std::wstring>& values);
    std::wstring ReadString(const wchar_t* section, const wchar_t* key, const std::wstring& defaultValue);
    void WriteString(const wchar_t* section, const wchar_t* key, const std::wstring& value);

    void RemoveObsoleteKey(const wchar_t* section, const wchar_t* key);
    void RemoveObsoleteSection(const wchar_t* section);

    std::wstring DecryptSetting(const std::wstring& hexInput);
    std::wstring EncryptSetting(const wchar_t* input);
};
