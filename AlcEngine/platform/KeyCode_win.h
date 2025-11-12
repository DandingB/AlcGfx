#pragma once
#include "KeyCode.h"

// Windows virtual-key (VK_*) to your KeyCode.
// Index with a BYTE (0x00..0xFF). Values not listed remain KeyCode::Unknown.
//
// Example usage:
//   KeyCode kc = g_winVkToKeyCode[static_cast<uint8_t>(vk)];
//
constexpr InputCode g_winVkToInputCode[256] = 
{
    // 0x00 – 0x07: mouse / undefined => Unknown

    [0x08] = InputCode::Backspace,   // VK_BACK
    [0x09] = InputCode::Tab,         // VK_TAB
    [0x0C] = InputCode::Unknown,     // VK_CLEAR (usually numpad 5 w/ NumLock off)
    [0x0D] = InputCode::Enter,       // VK_RETURN

    // 0x10–0x12 generic Shift/Ctrl/Alt (better to use left/right below)
    [0x10] = InputCode::Unknown,     // VK_SHIFT
    [0x11] = InputCode::Unknown,     // VK_CONTROL
    [0x12] = InputCode::Unknown,     // VK_MENU (Alt)

    [0x13] = InputCode::Pause,       // VK_PAUSE
    [0x14] = InputCode::CapsLock,    // VK_CAPITAL

    [0x1B] = InputCode::Escape,      // VK_ESCAPE

    [0x20] = InputCode::Space,       // VK_SPACE
    [0x21] = InputCode::PageUp,      // VK_PRIOR
    [0x22] = InputCode::PageDown,    // VK_NEXT
    [0x23] = InputCode::End,         // VK_END
    [0x24] = InputCode::Home,        // VK_HOME
    [0x25] = InputCode::ArrowLeft,   // VK_LEFT
    [0x26] = InputCode::ArrowUp,     // VK_UP
    [0x27] = InputCode::ArrowRight,  // VK_RIGHT
    [0x28] = InputCode::ArrowDown,   // VK_DOWN
    [0x2C] = InputCode::PrintScreen, // VK_SNAPSHOT
    [0x2D] = InputCode::Insert,      // VK_INSERT
    [0x2E] = InputCode::Delete,      // VK_DELETE

    // Number row (main keyboard): '0'–'9' → Digit0..Digit9
    [0x30] = InputCode::Digit0,
    [0x31] = InputCode::Digit1,
    [0x32] = InputCode::Digit2,
    [0x33] = InputCode::Digit3,
    [0x34] = InputCode::Digit4,
    [0x35] = InputCode::Digit5,
    [0x36] = InputCode::Digit6,
    [0x37] = InputCode::Digit7,
    [0x38] = InputCode::Digit8,
    [0x39] = InputCode::Digit9,

    // Letters: VK_A..VK_Z (0x41..0x5A)
    [0x41] = InputCode::A,
    [0x42] = InputCode::B,
    [0x43] = InputCode::C,
    [0x44] = InputCode::D,
    [0x45] = InputCode::E,
    [0x46] = InputCode::F,
    [0x47] = InputCode::G,
    [0x48] = InputCode::H,
    [0x49] = InputCode::I,
    [0x4A] = InputCode::J,
    [0x4B] = InputCode::K,
    [0x4C] = InputCode::L,
    [0x4D] = InputCode::M,
    [0x4E] = InputCode::N,
    [0x4F] = InputCode::O,
    [0x50] = InputCode::P,
    [0x51] = InputCode::Q,
    [0x52] = InputCode::R,
    [0x53] = InputCode::S,
    [0x54] = InputCode::T,
    [0x55] = InputCode::U,
    [0x56] = InputCode::V,
    [0x57] = InputCode::W,
    [0x58] = InputCode::X,
    [0x59] = InputCode::Y,
    [0x5A] = InputCode::Z,

    // Windows / Menu keys
    [0x5B] = InputCode::LeftSuper,   // VK_LWIN
    [0x5C] = InputCode::RightSuper,  // VK_RWIN
    [0x5D] = InputCode::Menu,        // VK_APPS

    // Numpad 0..9
    [0x60] = InputCode::Numpad0,     // VK_NUMPAD0
    [0x61] = InputCode::Numpad1,
    [0x62] = InputCode::Numpad2,
    [0x63] = InputCode::Numpad3,
    [0x64] = InputCode::Numpad4,
    [0x65] = InputCode::Numpad5,
    [0x66] = InputCode::Numpad6,
    [0x67] = InputCode::Numpad7,
    [0x68] = InputCode::Numpad8,
    [0x69] = InputCode::Numpad9,

    [0x6A] = InputCode::NumpadMultiply, // VK_MULTIPLY
    [0x6B] = InputCode::NumpadAdd,      // VK_ADD
    [0x6C] = InputCode::Unknown,        // VK_SEPARATOR
    [0x6D] = InputCode::NumpadSubtract, // VK_SUBTRACT
    [0x6E] = InputCode::NumpadDecimal,  // VK_DECIMAL
    [0x6F] = InputCode::NumpadDivide,   // VK_DIVIDE

    // Function keys
    [0x70] = InputCode::F1,
    [0x71] = InputCode::F2,
    [0x72] = InputCode::F3,
    [0x73] = InputCode::F4,
    [0x74] = InputCode::F5,
    [0x75] = InputCode::F6,
    [0x76] = InputCode::F7,
    [0x77] = InputCode::F8,
    [0x78] = InputCode::F9,
    [0x79] = InputCode::F10,
    [0x7A] = InputCode::F11,
    [0x7B] = InputCode::F12,
    [0x7C] = InputCode::F13,
    [0x7D] = InputCode::F14,
    [0x7E] = InputCode::F15,
    [0x7F] = InputCode::F16,
    [0x80] = InputCode::F17,
    [0x81] = InputCode::F18,
    [0x82] = InputCode::F19,
    [0x83] = InputCode::F20,
    [0x84] = InputCode::F21,
    [0x85] = InputCode::F22,
    [0x86] = InputCode::F23,
    [0x87] = InputCode::F24,

    [0x90] = InputCode::NumLock,     // VK_NUMLOCK
    [0x91] = InputCode::ScrollLock,  // VK_SCROLL

    // Distinct left/right modifiers
    [0xA0] = InputCode::LeftShift,   // VK_LSHIFT
    [0xA1] = InputCode::RightShift,  // VK_RSHIFT
    [0xA2] = InputCode::LeftCtrl,    // VK_LCONTROL
    [0xA3] = InputCode::RightCtrl,   // VK_RCONTROL
    [0xA4] = InputCode::LeftAlt,     // VK_LMENU
    [0xA5] = InputCode::RightAlt,    // VK_RMENU

    // Browser keys
    [0xA6] = InputCode::BrowserBack,
    [0xA7] = InputCode::BrowserForward,
    [0xA8] = InputCode::BrowserRefresh,
    [0xA9] = InputCode::BrowserStop,
    [0xAA] = InputCode::BrowserSearch,
    [0xAB] = InputCode::BrowserFavorites,
    [0xAC] = InputCode::BrowserHome,

    // Volume / media
    [0xAD] = InputCode::VolumeMute,
    [0xAE] = InputCode::VolumeDown,
    [0xAF] = InputCode::VolumeUp,
    [0xB0] = InputCode::MediaNextTrack,
    [0xB1] = InputCode::MediaPrevTrack,
    [0xB2] = InputCode::MediaStop,
    [0xB3] = InputCode::MediaPlayPause,

    // Launch keys
    [0xB4] = InputCode::Mail,        // VK_LAUNCH_MAIL
    [0xB5] = InputCode::MediaSelect, // VK_LAUNCH_MEDIA_SELECT
    [0xB6] = InputCode::Computer,    // VK_LAUNCH_APP1
    [0xB7] = InputCode::Calculator,  // VK_LAUNCH_APP2 (often mapped to calc on many keyboards)

    // OEM punctuation keys (US layout mapping)
    [0xBA] = InputCode::Semicolon,     // VK_OEM_1   ;:
    [0xBB] = InputCode::Equal,         // VK_OEM_PLUS =+
    [0xBC] = InputCode::Comma,         // VK_OEM_COMMA ,<
    [0xBD] = InputCode::Minus,         // VK_OEM_MINUS -_
    [0xBE] = InputCode::Period,        // VK_OEM_PERIOD .>
    [0xBF] = InputCode::Slash,         // VK_OEM_2   /?
    [0xC0] = InputCode::Grave,         // VK_OEM_3   `~

    [0xDB] = InputCode::LeftBracket,   // VK_OEM_4   [{
    [0xDC] = InputCode::Backslash,     // VK_OEM_5   \|
    [0xDD] = InputCode::RightBracket,  // VK_OEM_6   ]}
    [0xDE] = InputCode::Apostrophe,    // VK_OEM_7   '"
    // 0xDF = VK_OEM_8 (rare/OEM specific) -> Unknown

    // Intl / OEM specific (optional guesses)
    // [0xE2] = KeyCode::IntlBackslash, // VK_OEM_102 on some layouts
};

inline InputCode fromWinVk(uint8_t vk) 
{
    return g_winVkToInputCode[vk];
}

// 0 means "no VK mapping" for this KeyCode.
constexpr uint8_t g_inputCodeToWinVk[static_cast<size_t>(InputCode::Count)] = {
    // default-initialize everything to 0 (Unknown) first,
    // then override the ones we know:
    [static_cast<size_t>(InputCode::Backspace)]   = 0x08, // VK_BACK
    [static_cast<size_t>(InputCode::Tab)]         = 0x09, // VK_TAB
    [static_cast<size_t>(InputCode::Enter)]       = 0x0D, // VK_RETURN
    [static_cast<size_t>(InputCode::Pause)]       = 0x13, // VK_PAUSE
    [static_cast<size_t>(InputCode::CapsLock)]    = 0x14, // VK_CAPITAL
    [static_cast<size_t>(InputCode::Escape)]      = 0x1B, // VK_ESCAPE
    [static_cast<size_t>(InputCode::Space)]       = 0x20, // VK_SPACE
    [static_cast<size_t>(InputCode::PageUp)]      = 0x21, // VK_PRIOR
    [static_cast<size_t>(InputCode::PageDown)]    = 0x22, // VK_NEXT
    [static_cast<size_t>(InputCode::End)]         = 0x23, // VK_END
    [static_cast<size_t>(InputCode::Home)]        = 0x24, // VK_HOME
    [static_cast<size_t>(InputCode::ArrowLeft)]   = 0x25, // VK_LEFT
    [static_cast<size_t>(InputCode::ArrowUp)]     = 0x26, // VK_UP
    [static_cast<size_t>(InputCode::ArrowRight)]  = 0x27, // VK_RIGHT
    [static_cast<size_t>(InputCode::ArrowDown)]   = 0x28, // VK_DOWN
    [static_cast<size_t>(InputCode::PrintScreen)] = 0x2C, // VK_SNAPSHOT
    [static_cast<size_t>(InputCode::Insert)]      = 0x2D, // VK_INSERT
    [static_cast<size_t>(InputCode::Delete)]      = 0x2E, // VK_DELETE

    // Digits (main keyboard)
    [static_cast<size_t>(InputCode::Digit0)]      = 0x30,
    [static_cast<size_t>(InputCode::Digit1)]      = 0x31,
    [static_cast<size_t>(InputCode::Digit2)]      = 0x32,
    [static_cast<size_t>(InputCode::Digit3)]      = 0x33,
    [static_cast<size_t>(InputCode::Digit4)]      = 0x34,
    [static_cast<size_t>(InputCode::Digit5)]      = 0x35,
    [static_cast<size_t>(InputCode::Digit6)]      = 0x36,
    [static_cast<size_t>(InputCode::Digit7)]      = 0x37,
    [static_cast<size_t>(InputCode::Digit8)]      = 0x38,
    [static_cast<size_t>(InputCode::Digit9)]      = 0x39,

    // Letters
    [static_cast<size_t>(InputCode::A)]           = 0x41,
    [static_cast<size_t>(InputCode::B)]           = 0x42,
    [static_cast<size_t>(InputCode::C)]           = 0x43,
    [static_cast<size_t>(InputCode::D)]           = 0x44,
    [static_cast<size_t>(InputCode::E)]           = 0x45,
    [static_cast<size_t>(InputCode::F)]           = 0x46,
    [static_cast<size_t>(InputCode::G)]           = 0x47,
    [static_cast<size_t>(InputCode::H)]           = 0x48,
    [static_cast<size_t>(InputCode::I)]           = 0x49,
    [static_cast<size_t>(InputCode::J)]           = 0x4A,
    [static_cast<size_t>(InputCode::K)]           = 0x4B,
    [static_cast<size_t>(InputCode::L)]           = 0x4C,
    [static_cast<size_t>(InputCode::M)]           = 0x4D,
    [static_cast<size_t>(InputCode::N)]           = 0x4E,
    [static_cast<size_t>(InputCode::O)]           = 0x4F,
    [static_cast<size_t>(InputCode::P)]           = 0x50,
    [static_cast<size_t>(InputCode::Q)]           = 0x51,
    [static_cast<size_t>(InputCode::R)]           = 0x52,
    [static_cast<size_t>(InputCode::S)]           = 0x53,
    [static_cast<size_t>(InputCode::T)]           = 0x54,
    [static_cast<size_t>(InputCode::U)]           = 0x55,
    [static_cast<size_t>(InputCode::V)]           = 0x56,
    [static_cast<size_t>(InputCode::W)]           = 0x57,
    [static_cast<size_t>(InputCode::X)]           = 0x58,
    [static_cast<size_t>(InputCode::Y)]           = 0x59,
    [static_cast<size_t>(InputCode::Z)]           = 0x5A,

    // Windows / Menu
    [static_cast<size_t>(InputCode::LeftSuper)]   = 0x5B, // VK_LWIN
    [static_cast<size_t>(InputCode::RightSuper)]  = 0x5C, // VK_RWIN
    [static_cast<size_t>(InputCode::Menu)]        = 0x5D, // VK_APPS

    // Numpad
    [static_cast<size_t>(InputCode::Numpad0)]     = 0x60, // VK_NUMPAD0
    [static_cast<size_t>(InputCode::Numpad1)]     = 0x61,
    [static_cast<size_t>(InputCode::Numpad2)]     = 0x62,
    [static_cast<size_t>(InputCode::Numpad3)]     = 0x63,
    [static_cast<size_t>(InputCode::Numpad4)]     = 0x64,
    [static_cast<size_t>(InputCode::Numpad5)]     = 0x65,
    [static_cast<size_t>(InputCode::Numpad6)]     = 0x66,
    [static_cast<size_t>(InputCode::Numpad7)]     = 0x67,
    [static_cast<size_t>(InputCode::Numpad8)]     = 0x68,
    [static_cast<size_t>(InputCode::Numpad9)]     = 0x69,
    [static_cast<size_t>(InputCode::NumpadMultiply)] = 0x6A,
    [static_cast<size_t>(InputCode::NumpadAdd)]      = 0x6B,
    [static_cast<size_t>(InputCode::NumpadSubtract)] = 0x6D,
    [static_cast<size_t>(InputCode::NumpadDecimal)]  = 0x6E,
    [static_cast<size_t>(InputCode::NumpadDivide)]   = 0x6F,

    // Function keys
    [static_cast<size_t>(InputCode::F1)]          = 0x70,
    [static_cast<size_t>(InputCode::F2)]          = 0x71,
    [static_cast<size_t>(InputCode::F3)]          = 0x72,
    [static_cast<size_t>(InputCode::F4)]          = 0x73,
    [static_cast<size_t>(InputCode::F5)]          = 0x74,
    [static_cast<size_t>(InputCode::F6)]          = 0x75,
    [static_cast<size_t>(InputCode::F7)]          = 0x76,
    [static_cast<size_t>(InputCode::F8)]          = 0x77,
    [static_cast<size_t>(InputCode::F9)]          = 0x78,
    [static_cast<size_t>(InputCode::F10)]         = 0x79,
    [static_cast<size_t>(InputCode::F11)]         = 0x7A,
    [static_cast<size_t>(InputCode::F12)]         = 0x7B,
    [static_cast<size_t>(InputCode::F13)]         = 0x7C,
    [static_cast<size_t>(InputCode::F14)]         = 0x7D,
    [static_cast<size_t>(InputCode::F15)]         = 0x7E,
    [static_cast<size_t>(InputCode::F16)]         = 0x7F,
    [static_cast<size_t>(InputCode::F17)]         = 0x80,
    [static_cast<size_t>(InputCode::F18)]         = 0x81,
    [static_cast<size_t>(InputCode::F19)]         = 0x82,
    [static_cast<size_t>(InputCode::F20)]         = 0x83,
    [static_cast<size_t>(InputCode::F21)]         = 0x84,
    [static_cast<size_t>(InputCode::F22)]         = 0x85,
    [static_cast<size_t>(InputCode::F23)]         = 0x86,
    [static_cast<size_t>(InputCode::F24)]         = 0x87,

    [static_cast<size_t>(InputCode::NumLock)]     = 0x90,
    [static_cast<size_t>(InputCode::ScrollLock)]  = 0x91,

    // Left/right modifiers
    [static_cast<size_t>(InputCode::LeftShift)]   = 0xA0, // VK_LSHIFT
    [static_cast<size_t>(InputCode::RightShift)]  = 0xA1,
    [static_cast<size_t>(InputCode::LeftCtrl)]    = 0xA2, // VK_LCONTROL
    [static_cast<size_t>(InputCode::RightCtrl)]   = 0xA3,
    [static_cast<size_t>(InputCode::LeftAlt)]     = 0xA4, // VK_LMENU
    [static_cast<size_t>(InputCode::RightAlt)]    = 0xA5, // VK_RMENU

    // Browser
    [static_cast<size_t>(InputCode::BrowserBack)]      = 0xA6,
    [static_cast<size_t>(InputCode::BrowserForward)]   = 0xA7,
    [static_cast<size_t>(InputCode::BrowserRefresh)]   = 0xA8,
    [static_cast<size_t>(InputCode::BrowserStop)]      = 0xA9,
    [static_cast<size_t>(InputCode::BrowserSearch)]    = 0xAA,
    [static_cast<size_t>(InputCode::BrowserFavorites)] = 0xAB,
    [static_cast<size_t>(InputCode::BrowserHome)]      = 0xAC,

    // Volume / media
    [static_cast<size_t>(InputCode::VolumeMute)]       = 0xAD,
    [static_cast<size_t>(InputCode::VolumeDown)]       = 0xAE,
    [static_cast<size_t>(InputCode::VolumeUp)]         = 0xAF,
    [static_cast<size_t>(InputCode::MediaNextTrack)]   = 0xB0,
    [static_cast<size_t>(InputCode::MediaPrevTrack)]   = 0xB1,
    [static_cast<size_t>(InputCode::MediaStop)]        = 0xB2,
    [static_cast<size_t>(InputCode::MediaPlayPause)]   = 0xB3,

    // Launch keys
    [static_cast<size_t>(InputCode::Mail)]        = 0xB4,
    [static_cast<size_t>(InputCode::MediaSelect)] = 0xB5,
    [static_cast<size_t>(InputCode::Computer)]    = 0xB6,
    [static_cast<size_t>(InputCode::Calculator)]  = 0xB7,

    // OEM punctuation (US layout positions)
    [static_cast<size_t>(InputCode::Semicolon)]   = 0xBA, // VK_OEM_1
    [static_cast<size_t>(InputCode::Equal)]       = 0xBB, // VK_OEM_PLUS
    [static_cast<size_t>(InputCode::Comma)]       = 0xBC, // VK_OEM_COMMA
    [static_cast<size_t>(InputCode::Minus)]       = 0xBD, // VK_OEM_MINUS
    [static_cast<size_t>(InputCode::Period)]      = 0xBE, // VK_OEM_PERIOD
    [static_cast<size_t>(InputCode::Slash)]       = 0xBF, // VK_OEM_2
    [static_cast<size_t>(InputCode::Grave)]       = 0xC0, // VK_OEM_3
    [static_cast<size_t>(InputCode::LeftBracket)] = 0xDB, // VK_OEM_4
    [static_cast<size_t>(InputCode::Backslash)]   = 0xDC, // VK_OEM_5
    [static_cast<size_t>(InputCode::RightBracket)]= 0xDD, // VK_OEM_6
    [static_cast<size_t>(InputCode::Apostrophe)]  = 0xDE, // VK_OEM_7

    // IntlBackslash as VK_OEM_102 (0xE2) on ISO layouts
    [static_cast<size_t>(InputCode::IntlBackslash)] = 0xE2,
};

// Helper:
inline uint8_t toWinVk(InputCode kc) 
{
    auto idx = static_cast<size_t>(kc);
    return (idx < static_cast<size_t>(InputCode::Count)) ? g_inputCodeToWinVk[idx] : 0;
}