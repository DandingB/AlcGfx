#pragma once

enum class InputCode 
{
    Unknown = 0,

    // --- Alphanumeric section (US physical layout) ---

    // Letters
    A,
    B,
    C,
    D,
    E,
    F,
    G,
    H,
    I,
    J,
    K,
    L,
    M,
    N,
    O,
    P,
    Q,
    R,
    S,
    T,
    U,
    V,
    W,
    X,
    Y,
    Z,

    // Number row (above letters) – physical keys
    Digit1,   // "1" / "!" on US
    Digit2,   // "2" / "@"
    Digit3,   // "3" / "#"
    Digit4,   // "4" / "$"
    Digit5,   // "5" / "%"
    Digit6,   // "6" / "^"
    Digit7,   // "7" / "&"
    Digit8,   // "8" / "*"
    Digit9,   // "9" / "("
    Digit0,   // "0" / ")"

    // Symbol keys around the alphanumerics (US physical positions)
    Minus,         // "-" / "_"
    Equal,         // "=" / "+"
    LeftBracket,   // "[" / "{"
    RightBracket,  // "]" / "}"
    Backslash,     // "\" / "|" (US)
    Semicolon,     // ";" / ":"
    Apostrophe,    // "'" / "\""
    Grave,         // "`" / "~" (backtick)
    Comma,         // "," / "<"
    Period,        // "." / ">"
    Slash,         // "/" / "?"

    // --- Whitespace / editing / control ---

    Space,
    Enter,
    Tab,
    Backspace,
    Escape,
    CapsLock,

    // --- Function keys ---

    F1,
    F2,
    F3,
    F4,
    F5,
    F6,
    F7,
    F8,
    F9,
    F10,
    F11,
    F12,
    F13,
    F14,
    F15,
    F16,
    F17,
    F18,
    F19,
    F20,
    F21,
    F22,
    F23,
    F24,

    // --- Navigation cluster / editing keys ---

    Insert,
    Delete,
    Home,
    End,
    PageUp,
    PageDown,

    ArrowUp,
    ArrowDown,
    ArrowLeft,
    ArrowRight,

    // --- Lock keys ---

    NumLock,
    ScrollLock,

    // --- Numpad (numeric keypad) ---

    Numpad0,
    Numpad1,
    Numpad2,
    Numpad3,
    Numpad4,
    Numpad5,
    Numpad6,
    Numpad7,
    Numpad8,
    Numpad9,

    NumpadDecimal,   // "." on numpad
    NumpadDivide,    // "/"
    NumpadMultiply,  // "*"
    NumpadSubtract,  // "-"
    NumpadAdd,       // "+"
    NumpadEnter,     // numpad Enter
    NumpadEqual,     // numpad "=" (rare, but exists on some keyboards)

    // --- Modifier keys ---

    LeftShift,
    RightShift,
    LeftCtrl,
    RightCtrl,
    LeftAlt,
    RightAlt,
    LeftSuper,   // Windows / Command / “Super”
    RightSuper,
    // (Optional aliases, if you want; could be same value or separate)
    // LeftMeta,
    // RightMeta,

    // --- System / special keys ---

    PrintScreen,
    Pause,
    Menu,        // Application / Context-menu key

    // --- International / OEM keys ---
    // These correspond to physical keys present on ISO/JIS/Korean/etc layouts.
    // Not every keyboard has these; they just never appear if missing.

    IntlBackslash,  // The extra key near Left Shift on ISO layouts (often "<" / ">" / "|")
    IntlRo,         // JIS "RO" key
    IntlYen,        // JIS Yen key
    IntlHash,       // Some European boards (e.g. Non-US "#" / "~" key)
    IntlPipe,       // Sometimes separate pipe key

    // Language/mode keys used on some Asian layouts
    Lang1,          // e.g. Hangul / Kana
    Lang2,          // e.g. Hanja
    Lang3,
    Lang4,
    Lang5,

    // --- Media / volume keys ---

    VolumeMute,
    VolumeUp,
    VolumeDown,

    MediaNextTrack,
    MediaPrevTrack,
    MediaStop,
    MediaPlayPause,

    MediaSelect,
    MediaEject,

    // --- Browser & application launcher keys ---

    BrowserBack,
    BrowserForward,
    BrowserRefresh,
    BrowserStop,
    BrowserSearch,
    BrowserFavorites,
    BrowserHome,

    Mail,        // Launch mail
    Calculator,  // Launch calculator
    Computer,    // Launch “My Computer” / file browser

    // --- Custom / vendor / reserved ---

    // For future expansion or vendor-specific stuff.
    // You can also keep a range like Custom0..Custom15 if you want.

    MouseDeltaX,
    MouseDeltaY,

    MouseButtonLeft,
	MouseButtonRight,
	MouseButtonMiddle,

    Count // Not a key: just a sentinel for sizing arrays, etc.
};

enum class KeyState
{
    KEY_PRESSED,
    KEY_RELEASED
};