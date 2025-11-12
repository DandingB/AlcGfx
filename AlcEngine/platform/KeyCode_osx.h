#pragma once
#include "KeyCode.h"
#include <cstdint>
#include <vector>

// macOS CGKeyCode / NSEvent.keyCode (0..127) to KeyCode.
// Anything not listed stays KeyCode::Unknown.
//
// Example usage:
//   KeyCode kc = (keyCode < 128) ? g_macKeyCodeToKeyCode[keyCode] : KeyCode::Unknown;
//
constexpr InputCode g_macKeyCodeToInputCode[128] = 
{
    // Letters (ANSI layout)
    [0x00] = InputCode::A,          // kVK_ANSI_A
    [0x01] = InputCode::S,          // kVK_ANSI_S
    [0x02] = InputCode::D,          // kVK_ANSI_D
    [0x03] = InputCode::F,          // kVK_ANSI_F
    [0x04] = InputCode::H,          // kVK_ANSI_H
    [0x05] = InputCode::G,          // kVK_ANSI_G
    [0x06] = InputCode::Z,          // kVK_ANSI_Z
    [0x07] = InputCode::X,          // kVK_ANSI_X
    [0x08] = InputCode::C,          // kVK_ANSI_C
    [0x09] = InputCode::V,          // kVK_ANSI_V

    [0x0B] = InputCode::B,          // kVK_ANSI_B
    [0x0C] = InputCode::Q,          // kVK_ANSI_Q
    [0x0D] = InputCode::W,          // kVK_ANSI_W
    [0x0E] = InputCode::E,          // kVK_ANSI_E
    [0x0F] = InputCode::R,          // kVK_ANSI_R

    [0x10] = InputCode::Y,          // kVK_ANSI_Y
    [0x11] = InputCode::T,          // kVK_ANSI_T

    [0x12] = InputCode::Digit1,     // kVK_ANSI_1
    [0x13] = InputCode::Digit2,     // kVK_ANSI_2
    [0x14] = InputCode::Digit3,     // kVK_ANSI_3
    [0x15] = InputCode::Digit4,     // kVK_ANSI_4
    [0x16] = InputCode::Digit6,     // kVK_ANSI_6
    [0x17] = InputCode::Digit5,     // kVK_ANSI_5
    [0x18] = InputCode::Equal,      // kVK_ANSI_Equal (=+)
    [0x19] = InputCode::Digit9,     // kVK_ANSI_9
    [0x1A] = InputCode::Digit7,     // kVK_ANSI_7
    [0x1B] = InputCode::Minus,      // kVK_ANSI_Minus (-_)
    [0x1C] = InputCode::Digit8,     // kVK_ANSI_8
    [0x1D] = InputCode::Digit0,     // kVK_ANSI_0
    [0x1E] = InputCode::RightBracket, // kVK_ANSI_RightBracket
    [0x1F] = InputCode::O,          // kVK_ANSI_O

    [0x20] = InputCode::U,          // kVK_ANSI_U
    [0x21] = InputCode::LeftBracket,// kVK_ANSI_LeftBracket
    [0x22] = InputCode::I,          // kVK_ANSI_I
    [0x23] = InputCode::P,          // kVK_ANSI_P
    [0x24] = InputCode::Enter,      // kVK_Return
    [0x25] = InputCode::L,          // kVK_ANSI_L
    [0x26] = InputCode::J,          // kVK_ANSI_J
    [0x27] = InputCode::Apostrophe, // kVK_ANSI_Quote
    [0x28] = InputCode::K,          // kVK_ANSI_K
    [0x29] = InputCode::Semicolon,  // kVK_ANSI_Semicolon
    [0x2A] = InputCode::Backslash,  // kVK_ANSI_Backslash (US)
    [0x2B] = InputCode::Comma,      // kVK_ANSI_Comma
    [0x2C] = InputCode::Slash,      // kVK_ANSI_Slash
    [0x2D] = InputCode::N,          // kVK_ANSI_N
    [0x2E] = InputCode::M,          // kVK_ANSI_M
    [0x2F] = InputCode::Period,     // kVK_ANSI_Period

    [0x30] = InputCode::Tab,        // kVK_Tab
    [0x31] = InputCode::Space,      // kVK_Space
    [0x32] = InputCode::Grave,      // kVK_ANSI_Grave (`~)
    [0x33] = InputCode::Backspace,  // kVK_Delete (backspace)
    [0x35] = InputCode::Escape,     // kVK_Escape

    [0x37] = InputCode::LeftSuper,  // kVK_Command (Left Cmd)
    [0x38] = InputCode::LeftShift,  // kVK_Shift
    [0x39] = InputCode::CapsLock,   // kVK_CapsLock
    [0x3A] = InputCode::LeftAlt,    // kVK_Option
    [0x3B] = InputCode::LeftCtrl,   // kVK_Control

    [0x3C] = InputCode::RightShift, // kVK_RightShift
    [0x3D] = InputCode::RightAlt,   // kVK_RightOption
    [0x3E] = InputCode::RightCtrl,  // kVK_RightControl
    [0x3F] = InputCode::RightSuper, // kVK_Function or right command on some boards (tweak as you prefer)

    // F-keys
    [0x7A] = InputCode::F1,         // kVK_F1
    [0x78] = InputCode::F2,         // kVK_F2
    [0x63] = InputCode::F3,         // kVK_F3
    [0x76] = InputCode::F4,         // kVK_F4
    [0x60] = InputCode::F5,         // kVK_F5
    [0x61] = InputCode::F6,         // kVK_F6
    [0x62] = InputCode::F7,         // kVK_F7
    [0x64] = InputCode::F8,         // kVK_F8
    [0x65] = InputCode::F9,         // kVK_F9
    [0x6D] = InputCode::F10,        // kVK_F10
    [0x67] = InputCode::F11,        // kVK_F11
    [0x6F] = InputCode::F12,        // kVK_F12

    // Navigation / editing
    [0x72] = InputCode::Insert,     // kVK_Help (closest equivalent)
    [0x73] = InputCode::Home,       // kVK_Home
    [0x74] = InputCode::PageUp,     // kVK_PageUp
    [0x75] = InputCode::Delete,     // kVK_ForwardDelete
    [0x77] = InputCode::End,        // kVK_End
    [0x79] = InputCode::PageDown,   // kVK_PageDown
    [0x7B] = InputCode::ArrowLeft,  // kVK_LeftArrow
    [0x7C] = InputCode::ArrowRight, // kVK_RightArrow
    [0x7D] = InputCode::ArrowDown,  // kVK_DownArrow
    [0x7E] = InputCode::ArrowUp,    // kVK_UpArrow

    // Numpad
    [0x41] = InputCode::NumpadDecimal, // kVK_ANSI_KeypadDecimal
    [0x43] = InputCode::NumpadMultiply,// kVK_ANSI_KeypadMultiply
    [0x45] = InputCode::NumpadAdd,     // kVK_ANSI_KeypadPlus
    [0x47] = InputCode::NumLock,       // kVK_ANSI_KeypadClear (closest concept)
    [0x4B] = InputCode::NumpadDivide,  // kVK_ANSI_KeypadDivide
    [0x4C] = InputCode::NumpadEnter,   // kVK_ANSI_KeypadEnter
    [0x4E] = InputCode::NumpadSubtract,// kVK_ANSI_KeypadMinus

    [0x52] = InputCode::Numpad0,       // kVK_ANSI_Keypad0
    [0x53] = InputCode::Numpad1,
    [0x54] = InputCode::Numpad2,
    [0x55] = InputCode::Numpad3,
    [0x56] = InputCode::Numpad4,
    [0x57] = InputCode::Numpad5,
    [0x58] = InputCode::Numpad6,
    [0x59] = InputCode::Numpad7,
    [0x5B] = InputCode::Numpad8,
    [0x5C] = InputCode::Numpad9,
};

inline InputCode fromMacKeyCode(uint16_t keyCode) 
{
    return (keyCode < 128)
        ? g_macKeyCodeToInputCode[keyCode]
        : InputCode::Unknown;
}


// 0xFFFF means "no CGKeyCode mapping for this KeyCode".
constexpr uint16_t g_inputCodeToMacKeyCode[static_cast<size_t>(InputCode::Count)] = {
    // Letters (ANSI)
    [static_cast<size_t>(InputCode::A)] = 0x00,
    [static_cast<size_t>(InputCode::S)] = 0x01,
    [static_cast<size_t>(InputCode::D)] = 0x02,
    [static_cast<size_t>(InputCode::F)] = 0x03,
    [static_cast<size_t>(InputCode::H)] = 0x04,
    [static_cast<size_t>(InputCode::G)] = 0x05,
    [static_cast<size_t>(InputCode::Z)] = 0x06,
    [static_cast<size_t>(InputCode::X)] = 0x07,
    [static_cast<size_t>(InputCode::C)] = 0x08,
    [static_cast<size_t>(InputCode::V)] = 0x09,
    [static_cast<size_t>(InputCode::B)] = 0x0B,
    [static_cast<size_t>(InputCode::Q)] = 0x0C,
    [static_cast<size_t>(InputCode::W)] = 0x0D,
    [static_cast<size_t>(InputCode::E)] = 0x0E,
    [static_cast<size_t>(InputCode::R)] = 0x0F,
    [static_cast<size_t>(InputCode::Y)] = 0x10,
    [static_cast<size_t>(InputCode::T)] = 0x11,
    [static_cast<size_t>(InputCode::Digit1)] = 0x12,
    [static_cast<size_t>(InputCode::Digit2)] = 0x13,
    [static_cast<size_t>(InputCode::Digit3)] = 0x14,
    [static_cast<size_t>(InputCode::Digit4)] = 0x15,
    [static_cast<size_t>(InputCode::Digit6)] = 0x16,
    [static_cast<size_t>(InputCode::Digit5)] = 0x17,
    [static_cast<size_t>(InputCode::Equal)]  = 0x18,
    [static_cast<size_t>(InputCode::Digit9)] = 0x19,
    [static_cast<size_t>(InputCode::Digit7)] = 0x1A,
    [static_cast<size_t>(InputCode::Minus)]  = 0x1B,
    [static_cast<size_t>(InputCode::Digit8)] = 0x1C,
    [static_cast<size_t>(InputCode::Digit0)] = 0x1D,
    [static_cast<size_t>(InputCode::RightBracket)] = 0x1E,
    [static_cast<size_t>(InputCode::O)] = 0x1F,

    [static_cast<size_t>(InputCode::U)] = 0x20,
    [static_cast<size_t>(InputCode::LeftBracket)] = 0x21,
    [static_cast<size_t>(InputCode::I)] = 0x22,
    [static_cast<size_t>(InputCode::P)] = 0x23,
    [static_cast<size_t>(InputCode::Enter)] = 0x24,
    [static_cast<size_t>(InputCode::L)] = 0x25,
    [static_cast<size_t>(InputCode::J)] = 0x26,
    [static_cast<size_t>(InputCode::Apostrophe)] = 0x27,
    [static_cast<size_t>(InputCode::K)] = 0x28,
    [static_cast<size_t>(InputCode::Semicolon)] = 0x29,
    [static_cast<size_t>(InputCode::Backslash)] = 0x2A,
    [static_cast<size_t>(InputCode::Comma)] = 0x2B,
    [static_cast<size_t>(InputCode::Slash)] = 0x2C,
    [static_cast<size_t>(InputCode::N)] = 0x2D,
    [static_cast<size_t>(InputCode::M)] = 0x2E,
    [static_cast<size_t>(InputCode::Period)] = 0x2F,

    [static_cast<size_t>(InputCode::Tab)]       = 0x30,
    [static_cast<size_t>(InputCode::Space)]     = 0x31,
    [static_cast<size_t>(InputCode::Grave)]     = 0x32,
    [static_cast<size_t>(InputCode::Backspace)] = 0x33, // "Delete" key (backspace)
    [static_cast<size_t>(InputCode::Escape)]    = 0x35,

    // Modifiers / Command
    [static_cast<size_t>(InputCode::LeftSuper)]  = 0x37, // Command
    [static_cast<size_t>(InputCode::LeftShift)]  = 0x38,
    [static_cast<size_t>(InputCode::CapsLock)]   = 0x39,
    [static_cast<size_t>(InputCode::LeftAlt)]    = 0x3A, // Option
    [static_cast<size_t>(InputCode::LeftCtrl)]   = 0x3B,
    [static_cast<size_t>(InputCode::RightShift)] = 0x3C,
    [static_cast<size_t>(InputCode::RightAlt)]   = 0x3D,
    [static_cast<size_t>(InputCode::RightCtrl)]  = 0x3E,
    [static_cast<size_t>(InputCode::RightSuper)] = 0x3F, // Fn / right command, platform-dependent

    // F-keys
    [static_cast<size_t>(InputCode::F5)]  = 0x60,
    [static_cast<size_t>(InputCode::F6)]  = 0x61,
    [static_cast<size_t>(InputCode::F7)]  = 0x62,
    [static_cast<size_t>(InputCode::F3)]  = 0x63,
    [static_cast<size_t>(InputCode::F8)]  = 0x64,
    [static_cast<size_t>(InputCode::F9)]  = 0x65,
    [static_cast<size_t>(InputCode::F11)] = 0x67,
    [static_cast<size_t>(InputCode::F13)] = 0x69,
    [static_cast<size_t>(InputCode::F16)] = 0x6A,
    [static_cast<size_t>(InputCode::F14)] = 0x6B,
    [static_cast<size_t>(InputCode::F10)] = 0x6D,
    [static_cast<size_t>(InputCode::F12)] = 0x6F,
    [static_cast<size_t>(InputCode::F15)] = 0x71,
    [static_cast<size_t>(InputCode::F4)]  = 0x76,
    [static_cast<size_t>(InputCode::F2)]  = 0x78,
    [static_cast<size_t>(InputCode::F1)]  = 0x7A,

    // Navigation / editing
    [static_cast<size_t>(InputCode::Insert)]    = 0x72, // Help
    [static_cast<size_t>(InputCode::Home)]      = 0x73,
    [static_cast<size_t>(InputCode::PageUp)]    = 0x74,
    [static_cast<size_t>(InputCode::Delete)]    = 0x75, // Forward delete
    [static_cast<size_t>(InputCode::End)]       = 0x77,
    [static_cast<size_t>(InputCode::PageDown)]  = 0x79,
    [static_cast<size_t>(InputCode::ArrowLeft)] = 0x7B,
    [static_cast<size_t>(InputCode::ArrowRight)]= 0x7C,
    [static_cast<size_t>(InputCode::ArrowDown)] = 0x7D,
    [static_cast<size_t>(InputCode::ArrowUp)]   = 0x7E,

    // Numpad
    [static_cast<size_t>(InputCode::NumpadDecimal)]  = 0x41,
    [static_cast<size_t>(InputCode::NumpadMultiply)] = 0x43,
    [static_cast<size_t>(InputCode::NumpadAdd)]      = 0x45,
    [static_cast<size_t>(InputCode::NumLock)]        = 0x47, // Clear
    [static_cast<size_t>(InputCode::NumpadDivide)]   = 0x4B,
    [static_cast<size_t>(InputCode::NumpadEnter)]    = 0x4C,
    [static_cast<size_t>(InputCode::NumpadSubtract)] = 0x4E,

    [static_cast<size_t>(InputCode::Numpad0)] = 0x52,
    [static_cast<size_t>(InputCode::Numpad1)] = 0x53,
    [static_cast<size_t>(InputCode::Numpad2)] = 0x54,
    [static_cast<size_t>(InputCode::Numpad3)] = 0x55,
    [static_cast<size_t>(InputCode::Numpad4)] = 0x56,
    [static_cast<size_t>(InputCode::Numpad5)] = 0x57,
    [static_cast<size_t>(InputCode::Numpad6)] = 0x58,
    [static_cast<size_t>(InputCode::Numpad7)] = 0x59,
    [static_cast<size_t>(InputCode::Numpad8)] = 0x5B,
    [static_cast<size_t>(InputCode::Numpad9)] = 0x5C,
};

inline uint16_t toMacInputCode(InputCode kc) 
{
    auto idx = static_cast<size_t>(kc);
    return (idx < static_cast<size_t>(InputCode::Count))
        ? g_inputCodeToMacKeyCode[idx]
        : 0xFFFF;
}