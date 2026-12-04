#include "stdafx.h"
#include "GameConfig.h"

#ifdef _WIN32
#include <imagehlp.h>
#endif

#include <algorithm>
#include <array>
#include <cstdlib>
#include <optional>

#include "GameConfigConstants.h"
#include "GameConfigValidation.h"
#include "Core/Content/ContentStore.h"
#include "Core/Platform/UserFolder.h"
#include "Core/Utilities/Log/MuLogger.h"
#include "Core/Platform/WinCompat.h"
#include "Core/Platform/WinIni.h"  // private-profile (.ini) API
#include "Core/Platform/PlatformCrypto.h"

GameConfig& GameConfig::GetInstance()
{
    static GameConfig instance;
    return instance;
}

GameConfig::GameConfig()
{
    // Get executable directory and construct config path
    wchar_t exePath[MAX_PATH];
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);

    // Find the last path separator to get the directory. GetModuleFileNameW
    // returns backslashes on Windows but forward slashes on Linux (issue #462),
    // so accept either; truncating on the wrong one leaves the whole exe path
    // glued to "config.ini", and the file is silently never found (every
    // setting then falls back to its default).
    wchar_t* lastBackslash = wcsrchr(exePath, L'\\');
    wchar_t* lastForwardSlash = wcsrchr(exePath, L'/');
    // Relational comparison of pointers into different arrays (or with null) is
    // undefined behavior, and on Linux one of these is always null, so pick the
    // later separator only when both exist.
    wchar_t* lastSlash = nullptr;
    if (lastBackslash && lastForwardSlash)
        lastSlash = (lastBackslash > lastForwardSlash) ? lastBackslash : lastForwardSlash;
    else
        lastSlash = lastBackslash ? lastBackslash : lastForwardSlash;
    if (lastSlash)
    {
        *(lastSlash + 1) = L'\0';  // Keep the trailing separator
    }

#ifdef MU_ENABLE_CONTROL_SOCKET
    const char* overridePath = std::getenv(CfgFiles::CfgEnvConfigPath);
#else
    const char* overridePath = nullptr;
#endif
    m_configPath = GameConfigValidation::ResolveConfigPath(Core::Platform::UserFolder(), overridePath);
    if (overridePath == nullptr || overridePath[0] == '\0')
    {
        SeedFromExecutableFolder(std::filesystem::path(exePath) / CfgFiles::CfgFileName);
    }

    Load();
}

void GameConfig::SeedFromExecutableFolder(const std::filesystem::path& legacyConfig) const
{
    using Core::Platform::Seeded;
    const Seeded seeded = Core::Platform::SeedUserFile(m_configPath, legacyConfig,
                                                       Content::ReadFile(Core::Platform::ShippedDefaultsFile));
    const auto log = mu::log::Get("core");
    switch (seeded)
    {
    case Seeded::FromLegacy:
        log->info("config.ini: copied from the one next to the executable; that one is no longer read");
        break;
    case Seeded::FromDefaults:
        log->info("config.ini: created from {}", Core::Platform::ShippedDefaultsFile);
        break;
    case Seeded::Nothing:
        log->warn("config.ini: no {} to create it from; using built-in defaults", Core::Platform::ShippedDefaultsFile);
        break;
    case Seeded::Failed:
        log->error("config.ini: could not be created in the user folder");
        break;
    case Seeded::Existing:
        break;
    }
}

void GameConfig::Load()
{
    using namespace CfgSections;
    using namespace CfgKeys;
    using namespace CfgDefaults;

    m_windowWidth  = ReadInt(CfgSectionWindow, CfgKeyWidth, CfgDefaultWindowWidth);
    m_windowHeight = ReadInt(CfgSectionWindow, CfgKeyHeight, CfgDefaultWindowHeight);
    m_windowMode = ReadWindowMode();

    m_soundVolume  = ReadInt(CfgSectionAudio, CfgKeySoundVolume, CfgDefaultSoundVolume);
    m_musicVolume  = ReadInt(CfgSectionAudio, CfgKeyMusicVolume, CfgDefaultMusicVolume);

    m_rememberMe        = ReadBool(CfgSectionLogin, CfgKeyRememberMe, CfgDefaultRememberMe);
    m_savePassword      = ReadBool(CfgSectionLogin, CfgKeySavePassword, CfgDefaultSavePassword);
    m_languageSelection = ReadString(CfgSectionLogin, CfgKeyLanguage, CfgDefaultLanguage);
    m_encryptedUsername = ReadString(CfgSectionLogin, CfgKeyEncryptedUsername, CfgDefaultEncryptedUsername);
    m_encryptedPassword = ReadString(CfgSectionLogin, CfgKeyEncryptedPassword, CfgDefaultEncryptedPassword);

    m_serverIP = GameConfigValidation::ValidateServerIP(
        ReadString(CfgSectionConnectionSettings, CfgKeyServerIP, CfgDefaultServerIP), CfgDefaultServerIP);
    m_serverPort = GameConfigValidation::ValidateServerPort(
        ReadInt(CfgSectionConnectionSettings, CfgKeyServerPort, CfgDefaultServerPort), CfgDefaultServerPort);
    const std::wstring relay = ReadString(CfgSectionConnectionSettings, CfgKeyRelay, CfgDefaultRelay);
    m_relay = GameConfigValidation::ValidateRelay(relay);
    if (m_relay.empty() && !GameConfigValidation::ValidateServerIP(relay, L"").empty())
    {
        mu::log::Get("core")->error(
            "config.ini: Relay is not a ws:// or wss:// address with a host; connecting over TCP");
    }

    m_chatCommandFavourites = ReadStringList(L"ChatCommands", L"Favourite");
    m_chatCommandTemplates = ReadStringList(L"ChatCommands", L"Template");

    m_uiLocale = ReadString(CfgSectionUI, CfgKeyUILocale, CfgDefaultUILocale);
    m_translateItemNames = ReadBool(CfgSectionUI, CfgKeyTranslateItemNames, CfgDefaultTranslateItemNames);
    m_fontSelection = ReadString(CfgSectionUI, CfgKeyFont, CfgDefaultFont);
    m_rmlTheme = ReadString(CfgSectionUI, CfgKeyRmlTheme, CfgDefaultRmlTheme);
    m_uiScalePercent = std::clamp(ReadInt(CfgSectionUI, CfgKeyUIScalePercent, CfgDefaultUIScalePercent),
                                  CfgDefaults::CfgMinUIScalePercent, CfgDefaults::CfgMaxUIScalePercent);
    m_enableAnimationTaskPool =
        ReadBool(CfgSectionUI, CfgKeyEnableAnimationTaskPool, CfgDefaultEnableAnimationTaskPool);
    SetBuffCountdownSeconds(ReadInt(CfgSectionUI, CfgKeyBuffCountdownSeconds, CfgDefaultBuffCountdownSeconds));

    m_zoom = ReadInt(CfgSectionCamera, CfgKeyZoom, CfgDefaultZoom);
    LoadRenderSettings();

    // Strip keys/sections we used to write but no longer use, so user config
    // files don't accumulate orphans. Append one line per retired key — no
    // central registry of valid keys to keep in sync.
    RemoveObsoleteKey(CfgSectionGraphics, L"RenderTextType");
    RemoveObsoleteKey(CfgSectionGraphics, L"ColorDepth");      // 16/32bpp toggle, dead since fullscreen uses GetDesktopBitsPerPel
    RemoveObsoleteKey(CfgSectionAudio,    L"SoundEnabled");   // replaced by SoundVolume==0
    RemoveObsoleteKey(CfgSectionAudio,    L"MusicEnabled");   // replaced by MusicVolume==0
    RemoveObsoleteKey(CfgSectionAudio,    L"VolumeLevel");    // legacy single-volume key
    RemoveObsoleteKey(CfgSectionLogin,    L"Version");        // launcher metadata, never read by client
    RemoveObsoleteKey(CfgSectionLogin,    L"TestVersion");    // launcher metadata, never read by client
    RemoveObsoleteKey(CfgSectionRender,   L"CoreProfile");    // OpenGL context flag, unused since SDL GPU
    RemoveObsoleteSection(CfgSectionGraphics);                // empty after RenderTextType + ColorDepth removal
    RemoveObsoleteSection(L"PARTITION");                      // launcher metadata, never read by client
}

void GameConfig::Save()
{
    using namespace CfgSections;
    using namespace CfgKeys;

    WriteInt(CfgSectionWindow, CfgKeyWidth, m_windowWidth);
    WriteInt(CfgSectionWindow, CfgKeyHeight, m_windowHeight);
    WriteString(CfgSectionWindow, CfgKeyWindowMode, GameConfigValidation::FormatWindowMode(m_windowMode));
    // Mode replaces it; removed only now that Mode is written, so an older config.ini keeps its choice.
    RemoveObsoleteKey(CfgSectionWindow, CfgKeyWindowed);

    WriteInt(CfgSectionAudio, CfgKeySoundVolume, m_soundVolume);
    WriteInt(CfgSectionAudio, CfgKeyMusicVolume, m_musicVolume);

    WriteBool(CfgSectionLogin, CfgKeyRememberMe, m_rememberMe);
    WriteBool(CfgSectionLogin, CfgKeySavePassword, m_savePassword);
    WriteString(CfgSectionLogin, CfgKeyLanguage, m_languageSelection);
    WriteString(CfgSectionLogin, CfgKeyEncryptedUsername, m_encryptedUsername);
    WriteString(CfgSectionLogin, CfgKeyEncryptedPassword, m_encryptedPassword);

    WriteString(CfgSectionConnectionSettings, CfgKeyServerIP, m_serverIP);
    WriteInt(CfgSectionConnectionSettings, CfgKeyServerPort, m_serverPort);
    WriteString(CfgSectionConnectionSettings, CfgKeyRelay, m_relay);

    WriteStringList(L"ChatCommands", L"Favourite", m_chatCommandFavourites);
    WriteStringList(L"ChatCommands", L"Template", m_chatCommandTemplates);

    WriteString(CfgSectionUI, CfgKeyUILocale, m_uiLocale);
    WriteBool(CfgSectionUI, CfgKeyTranslateItemNames, m_translateItemNames);
    WriteString(CfgSectionUI, CfgKeyFont, m_fontSelection);
    WriteString(CfgSectionUI, CfgKeyRmlTheme, m_rmlTheme);
    WriteInt(CfgSectionUI, CfgKeyUIScalePercent, m_uiScalePercent);
    WriteInt(CfgSectionUI, CfgKeyBuffCountdownSeconds, m_buffCountdownSeconds);

    WriteInt(CfgSectionCamera, CfgKeyZoom, m_zoom);
    SaveRenderSettings();
}

void GameConfig::LoadRenderSettings()
{
    using namespace CfgSections;
    using namespace CfgKeys;
    using namespace CfgDefaults;

    m_sortParticleDraws = ReadBool(CfgSectionRender, CfgKeySortParticleDraws, CfgDefaultSortParticleDraws);
    m_vsyncEnabled = ReadBool(CfgSectionRender, CfgKeyVSync, CfgDefaultVSync);
    m_look = ReadLookPreset(m_configPath);
    m_anisotropy =
        GameConfigValidation::ValidateAnisotropy(ReadInt(CfgSectionRender, CfgKeyAnisotropy, CfgDefaultAnisotropy));
    m_antialiasing = GameConfigValidation::ValidateAntialiasing(
        ReadInt(CfgSectionRender, CfgKeyAntialiasing, CfgDefaultAntialiasing));
    m_edgeSmoothing = ReadBool(CfgSectionRender, CfgKeyEdgeSmoothing, CfgDefaultEdgeSmoothing);
    m_renderScale =
        GameConfigValidation::ValidateRenderScale(ReadInt(CfgSectionRender, CfgKeyRenderScale, CfgDefaultRenderScale));
    m_sharpness =
        GameConfigValidation::ValidateSharpness(ReadInt(CfgSectionRender, CfgKeySharpness, CfgDefaultSharpness));
    m_enhancedLighting = ReadBool(CfgSectionRender, CfgKeyEnhancedLighting, CfgDefaultEnhancedLighting);
    m_dynamicLights = ReadBool(CfgSectionRender, CfgKeyDynamicLights, CfgDefaultDynamicLights);
    m_sunlight = ReadBool(CfgSectionRender, CfgKeySunlight, CfgDefaultSunlight);
    m_lightMood = ReadBool(CfgSectionRender, CfgKeyLightMood, CfgDefaultLightMood);
    m_postProcessing = ReadBool(CfgSectionRender, CfgKeyPostProcessing, CfgDefaultPostProcessing);
    m_bloom = ReadBool(CfgSectionRender, CfgKeyBloom, CfgDefaultBloom);
    m_ambientOcclusion = ReadBool(CfgSectionRender, CfgKeyAmbientOcclusion, CfgDefaultAmbientOcclusion);
    SetStyle({ReadInt(CfgSectionRender, CfgKeyStyleBrightness, CfgDefaultStyleStep),
              ReadInt(CfgSectionRender, CfgKeyStyleWarmth, CfgDefaultStyleStep),
              ReadInt(CfgSectionRender, CfgKeyStyleContrast, CfgDefaultStyleStep)});
    m_enhancedMovement = ReadBool(CfgSectionRender, CfgKeyEnhancedMovement, CfgDefaultEnhancedMovement);

    m_renderBackend = GameConfigValidation::ValidateRenderBackend(
        ReadString(CfgSectionRender, CfgKeyRenderBackend, CfgDefaultRenderBackend), CfgDefaultRenderBackend);
    m_disableEffects = ReadBool(CfgSectionRender, CfgKeyDisableEffects, CfgDefaultDisableEffects);
    m_disableParticles = ReadBool(CfgSectionRender, CfgKeyDisableParticles, CfgDefaultDisableParticles);
    m_disableSkillEffectModels =
        ReadBool(CfgSectionRender, CfgKeyDisableSkillEffectModels, CfgDefaultDisableSkillEffectModels);
    m_disableBoids = ReadBool(CfgSectionRender, CfgKeyDisableBoids, CfgDefaultDisableBoids);
    m_disableWingShadow = ReadBool(CfgSectionRender, CfgKeyDisableWingShadow, CfgDefaultDisableWingShadow);
    m_disableBodyShadows = ReadBool(CfgSectionRender, CfgKeyDisableBodyShadows, CfgDefaultDisableBodyShadows);
    m_fpsCap = ReadInt(CfgSectionRender, CfgKeyFpsCap, CfgDefaultFpsCap);
    m_texturePack = ReadString(CfgSectionRender, CfgKeyTexturePack, CfgDefaultTexturePack);
    m_useS6PlayerModels = ReadBool(CfgSectionRender, CfgKeyUseS6PlayerModels, CfgDefaultUseS6PlayerModels);
}

void GameConfig::SaveRenderSettings()
{
    using namespace CfgSections;
    using namespace CfgKeys;

    WriteBool(CfgSectionRender, CfgKeyVSync, m_vsyncEnabled);
    WriteString(CfgSectionRender, CfgKeyLook, GameConfigValidation::FormatLook(m_look));
    WriteInt(CfgSectionRender, CfgKeyAnisotropy, m_anisotropy);
    WriteInt(CfgSectionRender, CfgKeyAntialiasing, m_antialiasing);
    WriteBool(CfgSectionRender, CfgKeyEdgeSmoothing, m_edgeSmoothing);
    WriteInt(CfgSectionRender, CfgKeyRenderScale, m_renderScale);
    WriteInt(CfgSectionRender, CfgKeySharpness, m_sharpness);
    WriteBool(CfgSectionRender, CfgKeyEnhancedLighting, m_enhancedLighting);
    WriteBool(CfgSectionRender, CfgKeyDynamicLights, m_dynamicLights);
    WriteBool(CfgSectionRender, CfgKeySunlight, m_sunlight);
    WriteBool(CfgSectionRender, CfgKeyLightMood, m_lightMood);
    WriteBool(CfgSectionRender, CfgKeyPostProcessing, m_postProcessing);
    WriteBool(CfgSectionRender, CfgKeyBloom, m_bloom);
    WriteBool(CfgSectionRender, CfgKeyAmbientOcclusion, m_ambientOcclusion);
    WriteInt(CfgSectionRender, CfgKeyStyleBrightness, m_style.brightness);
    WriteInt(CfgSectionRender, CfgKeyStyleWarmth, m_style.warmth);
    WriteInt(CfgSectionRender, CfgKeyStyleContrast, m_style.contrast);
    WriteBool(CfgSectionRender, CfgKeyEnhancedMovement, m_enhancedMovement);
    WriteBool(CfgSectionRender, CfgKeyDisableEffects, m_disableEffects);
    WriteBool(CfgSectionRender, CfgKeyDisableParticles, m_disableParticles);
    WriteBool(CfgSectionRender, CfgKeyDisableSkillEffectModels, m_disableSkillEffectModels);
    WriteBool(CfgSectionRender, CfgKeyDisableBoids, m_disableBoids);
    WriteBool(CfgSectionRender, CfgKeyDisableWingShadow, m_disableWingShadow);
    WriteBool(CfgSectionRender, CfgKeyDisableBodyShadows, m_disableBodyShadows);
    WriteInt(CfgSectionRender, CfgKeyFpsCap, m_fpsCap);
    WriteString(CfgSectionRender, CfgKeyTexturePack, m_texturePack);
    WriteBool(CfgSectionRender, CfgKeyUseS6PlayerModels, m_useS6PlayerModels);
}

LookPreset ReadLookPreset(const std::filesystem::path& configFile)
{
    std::array<wchar_t, 32> buffer{};
    GetPrivateProfileStringW(CfgSections::CfgSectionRender, CfgKeys::CfgKeyLook, L"", buffer.data(),
                             static_cast<DWORD>(buffer.size()), configFile.wstring().c_str());
    return GameConfigValidation::ValidateLook(buffer.data());
}

std::vector<std::wstring> GameConfig::ReadStringList(const wchar_t* section, const wchar_t* keyPrefix)
{
    std::vector<std::wstring> result;
    const auto count = ReadInt(section, (std::wstring(keyPrefix) + L"Count").c_str(), 0);
    for (int i = 0; i < count; ++i)
    {
        auto entry = ReadString(section, (std::wstring(keyPrefix) + std::to_wstring(i)).c_str(), L"");
        if (!entry.empty())
        {
            result.push_back(std::move(entry));
        }
    }

    return result;
}

void GameConfig::WriteStringList(const wchar_t* section, const wchar_t* keyPrefix,
                                 const std::vector<std::wstring>& values)
{
    WriteInt(section, (std::wstring(keyPrefix) + L"Count").c_str(), static_cast<int>(values.size()));
    for (size_t i = 0; i < values.size(); ++i)
    {
        WriteString(section, (std::wstring(keyPrefix) + std::to_wstring(i)).c_str(), values[i]);
    }
}

void GameConfig::SetChatCommandFavourites(const std::vector<std::wstring>& favourites)
{
    m_chatCommandFavourites = favourites;
    Save();
}

void GameConfig::SetChatCommandTemplates(const std::vector<std::wstring>& templates)
{
    m_chatCommandTemplates = templates;
    Save();
}

void GameConfig::SetWindowSize(int width, int height)
{
    m_windowWidth = width;
    m_windowHeight = height;
}

void GameConfig::SetWindowMode(WindowMode mode)
{
    m_windowMode = mode;
}

WindowMode GameConfig::ReadWindowMode()
{
    using namespace CfgSections;
    using namespace CfgKeys;

    std::optional<bool> legacyWindowed;
    if (!ReadString(CfgSectionWindow, CfgKeyWindowed, L"").empty())
    {
        legacyWindowed = ReadBool(CfgSectionWindow, CfgKeyWindowed, true);
    }
    return GameConfigValidation::ResolveWindowMode(ReadString(CfgSectionWindow, CfgKeyWindowMode, L""), legacyWindowed);
}

void GameConfig::SetSoundVolume(int level)
{
    m_soundVolume = level;
}

void GameConfig::SetMusicVolume(int level)
{
    m_musicVolume = level;
}

void GameConfig::SetVSyncEnabled(bool enabled)
{
    m_vsyncEnabled = enabled;
}

void GameConfig::SetLook(LookPreset look)
{
    m_look = look;
}

void GameConfig::SetAnisotropy(int anisotropy)
{
    m_anisotropy = GameConfigValidation::ValidateAnisotropy(anisotropy);
}

void GameConfig::SetAntialiasing(int samples)
{
    m_antialiasing = GameConfigValidation::ValidateAntialiasing(samples);
}

void GameConfig::SetRenderScale(int percent)
{
    m_renderScale = GameConfigValidation::ValidateRenderScale(percent);
}

void GameConfig::SetStyle(const Render::PostProcessing::PlayerStyle& style)
{
    m_style = {Render::PostProcessing::ClampStyleStep(style.brightness),
               Render::PostProcessing::ClampStyleStep(style.warmth),
               Render::PostProcessing::ClampStyleStep(style.contrast)};
}

void GameConfig::SetSharpness(int percent)
{
    m_sharpness = GameConfigValidation::ValidateSharpness(percent);
}

void GameConfig::SetDisableEffects(bool disabled)
{
    m_disableEffects = disabled;
}

void GameConfig::SetDisableParticles(bool disabled)
{
    m_disableParticles = disabled;
}

void GameConfig::SetDisableSkillEffectModels(bool disabled)
{
    m_disableSkillEffectModels = disabled;
}

void GameConfig::SetDisableBoids(bool disabled)
{
    m_disableBoids = disabled;
}

void GameConfig::SetDisableWingShadow(bool disabled)
{
    m_disableWingShadow = disabled;
}

void GameConfig::SetDisableBodyShadows(bool disabled)
{
    m_disableBodyShadows = disabled;
}

void GameConfig::SetFpsCap(int fps)
{
    m_fpsCap = fps;
}

void GameConfig::SetTexturePack(const std::wstring& pack)
{
    m_texturePack = pack;
}

void GameConfig::SetRememberMe(bool remember)
{
    m_rememberMe = remember;
}

void GameConfig::SetSavePassword(bool save)
{
    m_savePassword = save;
}

void GameConfig::ClearCredentials()
{
    m_encryptedUsername.clear();
    m_encryptedPassword.clear();
    m_savePassword = false;
    Save();
}

void GameConfig::SetLanguageSelection(const std::wstring& lang)
{
    m_languageSelection = lang;
}

void GameConfig::SetUILocale(const std::wstring& locale)
{
    m_uiLocale = locale;
}

void GameConfig::SetTranslateItemNames(bool translate)
{
    m_translateItemNames = translate;
}

void GameConfig::SetFontSelection(const std::wstring& font)
{
    m_fontSelection = font;
}

void GameConfig::SetRmlTheme(const std::wstring& theme)
{
    m_rmlTheme = theme;
}

void GameConfig::SetBuffCountdownSeconds(int seconds)
{
    m_buffCountdownSeconds =
        std::clamp(seconds, CfgDefaults::CfgMinBuffCountdownSeconds, CfgDefaults::CfgMaxBuffCountdownSeconds);
}

void GameConfig::SetUIScalePercent(int percent)
{
    // Clamped, not validated-and-rejected: every writer (the options window's UI-scale row, the
    // console command) is a user-facing dial, and silently keeping the previous value would look
    // like the control did nothing. See CfgMinUIScalePercent's own comment for the bounds.
    m_uiScalePercent = std::clamp(percent, CfgDefaults::CfgMinUIScalePercent, CfgDefaults::CfgMaxUIScalePercent);
}

void GameConfig::SetEncryptedUsername(const std::wstring& encryptedUsername)
{
    m_encryptedUsername = encryptedUsername;
}

void GameConfig::SetEncryptedPassword(const std::wstring& encryptedPassword)
{
    m_encryptedPassword = encryptedPassword;
}

void GameConfig::SetServerIP(const std::wstring& ip)
{
    m_serverIP = GameConfigValidation::ValidateServerIP(ip, CfgDefaults::CfgDefaultServerIP);
}

void GameConfig::SetServerPort(int port)
{
    m_serverPort = GameConfigValidation::ValidateServerPort(port, CfgDefaults::CfgDefaultServerPort);
}

void GameConfig::SetZoom(int zoom)
{
    m_zoom = zoom;
}

// Helper function to convert binary data to hex string
std::wstring GameConfig::BinaryToHex(const BYTE* data, DWORD size)
{
    std::wstring hex;
    hex.reserve(size * 2);

    const wchar_t hexChars[] = L"0123456789ABCDEF";
    for (DWORD i = 0; i < size; ++i)
    {
        hex += hexChars[(data[i] >> 4) & 0x0F];
        hex += hexChars[data[i] & 0x0F];
    }

    return hex;
}

// Helper function to convert hex string to binary data
std::vector<BYTE> GameConfig::HexToBinary(const std::wstring& hex)
{
    std::vector<BYTE> binary;

    if (hex.empty() || hex.length() % 2 != 0)
        return binary;

    binary.reserve(hex.length() / 2);

    auto hex_char_to_byte = [](wchar_t c) -> BYTE {
        if (c >= L'0' && c <= L'9') return (c - L'0');
        if (c >= L'a' && c <= L'f') return (c - L'a' + 10);
        return (c - L'A' + 10);
    };

    for (size_t i = 0; i < hex.length(); i += 2)
    {
        wchar_t high = hex[i];
        wchar_t low = hex[i + 1];

        if (!iswxdigit(high) || !iswxdigit(low))
        {
            // Invalid hex character detected, return empty vector
            return {};
        }

        binary.push_back((hex_char_to_byte(high) << 4) | hex_char_to_byte(low));
    }

    return binary;
}

void GameConfig::DecryptCredentials(wchar_t* outUser, wchar_t* outPass, size_t userBufSize, size_t passBufSize)
{
    // Start empty so a missing username/password never leaves stale text behind.
    if (outUser && userBufSize) outUser[0] = L'\0';
    if (outPass && passBufSize) outPass[0] = L'\0';

    // Decrypt Username
    std::wstring user = DecryptSetting(GetEncryptedUsername());
    if (!user.empty() && outUser && userBufSize) {
        wcsncpy_s(outUser, userBufSize, user.c_str(), _TRUNCATE);
    }

    // Decrypt Password only when the player consented to storing it; otherwise
    // only the username is remembered.
    if (m_savePassword) {
        std::wstring pass = DecryptSetting(GetEncryptedPassword());
        if (!pass.empty() && outPass && passBufSize) {
            wcsncpy_s(outPass, passBufSize, pass.c_str(), _TRUNCATE);
        }
    }
}

// Helper functions using Windows INI API
void GameConfig::WriteEntry(const wchar_t* section, const wchar_t* key, const wchar_t* value)
{
    WritePrivateProfileStringW(section, key, value, m_configPath.wstring().c_str());
    Core::Platform::UserFilesChanged();
}

int GameConfig::ReadInt(const wchar_t* section, const wchar_t* key, int defaultValue) const
{
    return GetPrivateProfileIntW(section, key, defaultValue, m_configPath.wstring().c_str());
}

void GameConfig::WriteInt(const wchar_t* section, const wchar_t* key, int value)
{
    wchar_t buffer[32];
    swprintf_s(buffer, L"%d", value);

    WriteEntry(section, key, buffer);
}

bool GameConfig::ReadBool(const wchar_t* section, const wchar_t* key, bool defaultValue) const
{
    return GetPrivateProfileIntW(section, key, defaultValue ? 1 : 0, m_configPath.wstring().c_str()) != 0;
}

void GameConfig::WriteBool(const wchar_t* section, const wchar_t* key, bool value)
{
    WriteEntry(section, key, value ? L"1" : L"0");
}

std::wstring GameConfig::ReadString(const wchar_t* section, const wchar_t* key, const std::wstring& defaultValue)
{
    std::vector<wchar_t> buffer(2048);
    while (true)
    {
        DWORD charsRead = GetPrivateProfileStringW(section, key, defaultValue.c_str(), buffer.data(), static_cast<DWORD>(buffer.size()), m_configPath.wstring().c_str());
        if (charsRead < buffer.size() - 1)
        {
            return std::wstring(buffer.data());
        }
        buffer.resize(buffer.size() * 2);
    }
}

void GameConfig::WriteString(const wchar_t* section, const wchar_t* key, const std::wstring& value)
{
    WriteEntry(section, key, value.c_str());
}

void GameConfig::RemoveObsoleteKey(const wchar_t* section, const wchar_t* key)
{
    // Passing nullptr as the value deletes the key (Windows INI API).
    WriteEntry(section, key, nullptr);
}

void GameConfig::RemoveObsoleteSection(const wchar_t* section)
{
    // Passing nullptr as the key deletes the entire section.
    WriteEntry(section, nullptr, nullptr);
}

std::wstring GameConfig::DecryptSetting(const std::wstring& hexInput)
{
    if (hexInput.empty()) return L"";

    // Convert Hex String back to Binary Blob
    std::vector<BYTE> encryptedData = HexToBinary(hexInput);
    if (encryptedData.empty()) return L"";

    std::vector<std::uint8_t> decryptedData;
    if (mu_decrypt_blob(encryptedData.data(), encryptedData.size(), decryptedData) ||
        mu_decrypt_legacy_blob(encryptedData.data(), encryptedData.size(), decryptedData))
    {
        std::wstring result(reinterpret_cast<const wchar_t*>(decryptedData.data()), decryptedData.size() / sizeof(wchar_t));
        if (!result.empty() && result.back() == L'\0') {
            result.pop_back();
        }
        return result;
    }

    return L"";
}

std::wstring GameConfig::EncryptSetting(const wchar_t* input)
{
    if (!input || wcslen(input) == 0) return L"";

    const std::size_t inputSize = (wcslen(input) + 1) * sizeof(wchar_t);
    std::vector<std::uint8_t> encryptedData;
    if (mu_encrypt_blob(input, inputSize, encryptedData))
    {
        return BinaryToHex(encryptedData.data(), static_cast<DWORD>(encryptedData.size()));
    }
    return L"";
}

void GameConfig::EncryptAndSaveCredentials(const wchar_t* user, const wchar_t* pass)
{
    if (!mu_credentials_available())
    {
        static bool reported = false;
        if (!reported)
        {
            g_ErrorReport.Write(L"Saved logins are not available on this platform.\r\n");
            reported = true;
        }
        return;
    }

    std::wstring encUser = EncryptSetting(user);
    if (encUser.empty())
    {
        // No username to remember; leave any prior credentials untouched.
        return;
    }

    SetEncryptedUsername(encUser);

    // The password is persisted only with explicit consent. Without it, clear
    // any previously stored password so it never lingers in config.ini.
    if (m_savePassword)
    {
        std::wstring encryptedPassword = EncryptSetting(pass);
        if (encryptedPassword.empty())
        {
            g_ErrorReport.Write(L"Failed to encrypt saved credentials.\r\n");
            return;
        }
        SetEncryptedPassword(encryptedPassword);
    }
    else
    {
        SetEncryptedPassword(L"");
    }

    Save(); // Actually write to the .ini file
}

void GameConfig::SetUseS6PlayerModels(bool useOriginal)
{
    m_useS6PlayerModels = useOriginal;
}
