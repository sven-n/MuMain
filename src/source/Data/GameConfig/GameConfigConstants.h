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
}

namespace CfgKeys
{
    // Window
    inline constexpr wchar_t CfgKeyWidth[]      = L"Width";
    inline constexpr wchar_t CfgKeyHeight[]     = L"Height";
    // Windowed, Borderless or Fullscreen (WindowMode).
    inline constexpr wchar_t CfgKeyWindowMode[] = L"Mode";
    // The window mode of older clients, 1 a window and 0 fullscreen: read when Mode is missing, removed on save.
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
    inline constexpr wchar_t CfgKeyRelay[] = L"Relay";

    // UI
    inline constexpr wchar_t CfgKeyUILocale[] = L"Locale";
    inline constexpr wchar_t CfgKeyFont[]     = L"Font";
    // Whether item names follow the UI language; off keeps them English.
    inline constexpr wchar_t CfgKeyTranslateItemNames[] = L"TranslateItemNames";
    // Active RmlUi theme name ("legacy"/"modern"), Data/Interface/RmlUi/themes/<name>/. Not yet
    // a full runtime hot-swap -- read once at startup. See UI::RmlBridge::RmlTheme.
    inline constexpr wchar_t CfgKeyRmlTheme[] = L"RmlTheme";
    // Global RmlUi UI scale, as a percentage (100 = normal). Drives
    // Rml::Context::SetDensityIndependentPixelRatio(). Only RCSS authored in `dp` units responds
    // to this; existing `px`-authored windows are unaffected until retrofitted.
    inline constexpr wchar_t CfgKeyUIScalePercent[] = L"UIScalePercent";
    // Animates characters on worker threads when many are in view. Off unless set here or
    // started with --enable-taskpool; manual config.ini edit only.
    inline constexpr wchar_t CfgKeyEnableAnimationTaskPool[] = L"EnableAnimationTaskPool";
    // Under how many seconds left a buff icon shows its seconds (buffs design B6, B14); 0 shows none.
    inline constexpr wchar_t CfgKeyBuffCountdownSeconds[] = L"BuffCountdownSeconds";

    // Camera
    inline constexpr wchar_t CfgKeyZoom[] = L"Zoom";

    // Render
    inline constexpr wchar_t CfgKeySortParticleDraws[] = L"SortParticleDraws";
    inline constexpr wchar_t CfgKeyVSync[] = L"VSync";
    // The look preset: Classic or Enhanced (texture filtering, Enhanced lighting,
    // dynamic model lights, the light mood at full strength and post-processing).
    // A missing or invalid value is the default.
    inline constexpr wchar_t CfgKeyLook[] = L"Look";
    // Anisotropic filtering of every texture with mip levels: world textures in the Enhanced
    // look, upscaled textures in both looks. 1 is off.
    inline constexpr wchar_t CfgKeyAnisotropy[] = L"Anisotropy";
    // Multisample anti-aliasing of the Enhanced look: 0 (off), 2, 4 or 8 samples per pixel.
    inline constexpr wchar_t CfgKeyAntialiasing[] = L"Antialiasing";
    // Edge smoothing (FXAA) of the Enhanced look, beside the multisampling: 1 on, 0 off.
    inline constexpr wchar_t CfgKeyEdgeSmoothing[] = L"EdgeSmoothing";
    // The Enhanced look's 3D scene drawn at this share of the window's size, 50 to 100 (percent), and
    // upscaled to it (FSR 1); 100 draws at the window's size.
    inline constexpr wchar_t CfgKeyRenderScale[] = L"RenderScale";
    // Sharpening of the Enhanced look's 3D scene (FSR 1), 0 (none) to 100.
    inline constexpr wchar_t CfgKeySharpness[] = L"Sharpness";
    // The Enhanced look's features the player keeps on; Classic ignores them.
    inline constexpr wchar_t CfgKeyEnhancedLighting[] = L"EnhancedLighting";
    inline constexpr wchar_t CfgKeyDynamicLights[] = L"DynamicLights";
    inline constexpr wchar_t CfgKeySunlight[] = L"Sunlight";
    inline constexpr wchar_t CfgKeyLightMood[] = L"LightMood";
    inline constexpr wchar_t CfgKeyPostProcessing[] = L"PostProcessing";
    // Quality switches inside post-processing: off removes the pass whatever the look's strength.
    inline constexpr wchar_t CfgKeyBloom[] = L"Bloom";
    inline constexpr wchar_t CfgKeyAmbientOcclusion[] = L"AmbientOcclusion";
    // The player's style choices (Render/PostProcessing/PlayerStyle.h), in steps; 0 leaves the look as it is.
    inline constexpr wchar_t CfgKeyStyleBrightness[] = L"StyleBrightness";
    inline constexpr wchar_t CfgKeyStyleWarmth[] = L"StyleWarmth";
    inline constexpr wchar_t CfgKeyStyleContrast[] = L"StyleContrast";
    // The character realism features (smooth turning, look-at, flight feel, mount lean, foot
    // placement and the like); off moves and draws characters as before them. Both looks.
    inline constexpr wchar_t CfgKeyEnhancedMovement[] = L"EnhancedMovement";

    inline constexpr wchar_t CfgKeyRenderBackend[] = L"Backend";
    // DXP-23's per-system effect-cost toggles (MainScene.h's SetDisableEffects/SetDisableParticles/
    // SetDisableSkillEffectModels/SetDisableBoids/SetDisableWingShadow), originally console-only
    // ($effects ...) diagnostics -- promoted to persisted, in-game-options-exposed settings since
    // they're functionally just "reduce rendering cost for a low-end PC."
    inline constexpr wchar_t CfgKeyDisableEffects[] = L"DisableEffects";
    inline constexpr wchar_t CfgKeyDisableParticles[] = L"DisableParticles";
    inline constexpr wchar_t CfgKeyDisableSkillEffectModels[] = L"DisableSkillEffectModels";
    inline constexpr wchar_t CfgKeyDisableBoids[] = L"DisableBoids";
    inline constexpr wchar_t CfgKeyDisableWingShadow[] = L"DisableWingShadow";
    // Every body shadow: characters, their wings and pets, objects and wildlife.
    inline constexpr wchar_t CfgKeyDisableBodyShadows[] = L"DisableBodyShadows";
    // User-chosen FPS cap when VSync is off; -1 = uncapped. Same promotion story as the toggles
    // above, this time for the console-only `$fps <N>` diagnostic.
    inline constexpr wchar_t CfgKeyFpsCap[] = L"FpsCap";
    // Active texture pack, a folder in Data/TexturePacks; empty = the original textures. Read once
    // at startup -- see Render::Textures::TexturePack.
    inline constexpr wchar_t CfgKeyTexturePack[] = L"TexturePack";
    inline constexpr wchar_t CfgKeyUseS6PlayerModels[] = L"UseS6PlayerModels";
}

namespace CfgDefaults
{
    inline constexpr int  CfgDefaultWindowWidth  = 1024;
    inline constexpr int  CfgDefaultWindowHeight = 768;
    inline constexpr wchar_t CfgDefaultWindowMode[] = L"Windowed";

    inline constexpr int  CfgDefaultSoundVolume = 5;
    inline constexpr int  CfgDefaultMusicVolume = 5;

    inline constexpr bool CfgDefaultRememberMe = false;
    inline constexpr bool CfgDefaultSavePassword = false;
    inline constexpr wchar_t CfgDefaultLanguage[] = L"Eng";
    inline constexpr wchar_t CfgDefaultEncryptedUsername[] = L"";
    inline constexpr wchar_t CfgDefaultEncryptedPassword[] = L"";

    inline constexpr wchar_t CfgDefaultServerIP[] = L"localhost";
    inline constexpr int CfgDefaultServerPort = 44406;
    inline constexpr wchar_t CfgDefaultRelay[] = L"";

    inline constexpr int CfgDefaultZoom = 1735;  // OrbitalCamera DEFAULT_RADIUS — matches Default-cam camera-to-Hero distance

    // I18N locale code; "en" is the default the resx generator falls back to.
    inline constexpr wchar_t CfgDefaultUILocale[] = L"en";
    inline constexpr bool CfgDefaultTranslateItemNames = true;

    // UI font family name. Empty = each platform's built-in default (Tahoma on
    // Windows, fontconfig "sans-serif" on Linux), so the look is unchanged until
    // the user picks a font. Any value is passed through as the GDI face name.
    inline constexpr wchar_t CfgDefaultFont[] = L"";

    // "legacy" reproduces the pre-RmlUi look with programmatic RCSS and no sprite dependency.
    // Defaults to legacy so nothing changes for existing players until they opt in.
    inline constexpr wchar_t CfgDefaultRmlTheme[] = L"legacy";

    // 100% = unscaled. The options window's UI tab offers a fixed ladder of values
    // (UI::Options::UIScalePercentChoices()); a hand-edited config.ini may hold anything in
    // [CfgMinUIScalePercent, CfgMaxUIScalePercent].
    inline constexpr int CfgDefaultUIScalePercent = 100;

    // Bounds GameConfig clamps to, on load and on set. Below 75% text gets too small to read;
    // above 150% a docked panel no longer fits a small window.
    inline constexpr int CfgMinUIScalePercent = 75;
    inline constexpr int CfgMaxUIScalePercent = 150;

    inline constexpr bool CfgDefaultEnableAnimationTaskPool = false;

    // The buff countdown (B14): 10 s by default, 0 (off) to 30 s, clamped on load and on set.
    inline constexpr int CfgDefaultBuffCountdownSeconds = 10;
    inline constexpr int CfgMinBuffCountdownSeconds = 0;
    inline constexpr int CfgMaxBuffCountdownSeconds = 30;

    // Opt-in until real effects have been visually checked on target hardware.
    inline constexpr bool CfgDefaultSortParticleDraws = false;
    inline constexpr bool CfgDefaultVSync = true;

    // The look a missing or invalid [Render] Look stands for.
    inline constexpr wchar_t CfgDefaultLook[] = L"Classic";
    // 8x anisotropy on textures with mip levels.
    inline constexpr int CfgDefaultAnisotropy = 8;

    // The samples the Enhanced look renders with (Classic renders without); a
    // requested count is lowered to what the GPU supports.
    inline constexpr int CfgDefaultAntialiasing = 4;
    // Off: the Enhanced look stays as it was until a player switches it on.
    inline constexpr bool CfgDefaultEdgeSmoothing = false;
    // The window's size and no sharpening: the Enhanced look as it was.
    inline constexpr int CfgDefaultRenderScale = 100;
    inline constexpr int CfgDefaultSharpness = 0;
    inline constexpr bool CfgDefaultEnhancedLighting = true;
    inline constexpr bool CfgDefaultDynamicLights = true;
    inline constexpr bool CfgDefaultSunlight = true;
    inline constexpr bool CfgDefaultLightMood = true;
    inline constexpr bool CfgDefaultPostProcessing = true;
    inline constexpr bool CfgDefaultBloom = true;
    inline constexpr bool CfgDefaultAmbientOcclusion = true;
    inline constexpr int CfgDefaultStyleStep = 0;
    inline constexpr bool CfgDefaultEnhancedMovement = false;

    inline constexpr bool CfgDefaultDisableEffects = false;
    inline constexpr bool CfgDefaultDisableParticles = false;
    inline constexpr bool CfgDefaultDisableSkillEffectModels = false;
    inline constexpr bool CfgDefaultDisableBoids = false;
    inline constexpr bool CfgDefaultDisableWingShadow = false;
    inline constexpr bool CfgDefaultDisableBodyShadows = false;
    inline constexpr int CfgDefaultFpsCap = -1;  // Uncapped
    inline constexpr wchar_t CfgDefaultTexturePack[] = L""; // The original textures
    inline constexpr bool CfgDefaultUseS6PlayerModels = true;

    // "default" = the target's pick (its GPU device adapter: Vulkan on Windows to avoid
    // D3D12's vsync-cap bug; SDL's own auto-pick elsewhere). Other accepted values:
    // "vulkan", "direct3d12" (alias "d3d12"), "metal" -- forces that SDL_gpu driver on any
    // platform, falling back to auto-pick with a warning log if it's unavailable.
    inline constexpr wchar_t CfgDefaultRenderBackend[] = L"default";
}

namespace CfgFiles
{
inline constexpr wchar_t CfgFileName[] = L"config.ini";
// Developer builds (the control socket): the config file to use instead of the one beside the
// executable, so a scripted client runs with settings of its own and leaves the player's alone.
inline constexpr char CfgEnvConfigPath[] = "MU_CONFIG_PATH";
} // namespace CfgFiles
