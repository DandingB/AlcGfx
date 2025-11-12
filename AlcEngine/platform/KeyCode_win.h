#pragma once
#include "KeyCode.h"
#include <Windows.h>

// Windows VK -> InputCode
// vk is typically WPARAM from WM_KEYDOWN / WM_SYSKEYDOWN.
inline InputCode fromWinVk(int vk)
{
    switch (vk)
    {
        // Basic control / navigation
    case VK_BACK:      return InputCode::Backspace;
    case VK_TAB:       return InputCode::Tab;
    case VK_RETURN:    return InputCode::Enter;
    case VK_PAUSE:     return InputCode::Pause;
    case VK_CAPITAL:   return InputCode::CapsLock;
    case VK_ESCAPE:    return InputCode::Escape;
    case VK_SPACE:     return InputCode::Space;
    case VK_PRIOR:     return InputCode::PageUp;
    case VK_NEXT:      return InputCode::PageDown;
    case VK_END:       return InputCode::End;
    case VK_HOME:      return InputCode::Home;
    case VK_LEFT:      return InputCode::ArrowLeft;
    case VK_UP:        return InputCode::ArrowUp;
    case VK_RIGHT:     return InputCode::ArrowRight;
    case VK_DOWN:      return InputCode::ArrowDown;
    case VK_SNAPSHOT:  return InputCode::PrintScreen;
    case VK_INSERT:    return InputCode::Insert;
    case VK_DELETE:    return InputCode::Delete;

        // Main digit row
    case '0':          return InputCode::Digit0;
    case '1':          return InputCode::Digit1;
    case '2':          return InputCode::Digit2;
    case '3':          return InputCode::Digit3;
    case '4':          return InputCode::Digit4;
    case '5':          return InputCode::Digit5;
    case '6':          return InputCode::Digit6;
    case '7':          return InputCode::Digit7;
    case '8':          return InputCode::Digit8;
    case '9':          return InputCode::Digit9;

        // Letters
    case 'A':          return InputCode::A;
    case 'B':          return InputCode::B;
    case 'C':          return InputCode::C;
    case 'D':          return InputCode::D;
    case 'E':          return InputCode::E;
    case 'F':          return InputCode::F;
    case 'G':          return InputCode::G;
    case 'H':          return InputCode::H;
    case 'I':          return InputCode::I;
    case 'J':          return InputCode::J;
    case 'K':          return InputCode::K;
    case 'L':          return InputCode::L;
    case 'M':          return InputCode::M;
    case 'N':          return InputCode::N;
    case 'O':          return InputCode::O;
    case 'P':          return InputCode::P;
    case 'Q':          return InputCode::Q;
    case 'R':          return InputCode::R;
    case 'S':          return InputCode::S;
    case 'T':          return InputCode::T;
    case 'U':          return InputCode::U;
    case 'V':          return InputCode::V;
    case 'W':          return InputCode::W;
    case 'X':          return InputCode::X;
    case 'Y':          return InputCode::Y;
    case 'Z':          return InputCode::Z;

        // Windows / menu
    case VK_LWIN:      return InputCode::LeftSuper;
    case VK_RWIN:      return InputCode::RightSuper;
    case VK_APPS:      return InputCode::Menu;

        // Numpad
    case VK_NUMPAD0:   return InputCode::Numpad0;
    case VK_NUMPAD1:   return InputCode::Numpad1;
    case VK_NUMPAD2:   return InputCode::Numpad2;
    case VK_NUMPAD3:   return InputCode::Numpad3;
    case VK_NUMPAD4:   return InputCode::Numpad4;
    case VK_NUMPAD5:   return InputCode::Numpad5;
    case VK_NUMPAD6:   return InputCode::Numpad6;
    case VK_NUMPAD7:   return InputCode::Numpad7;
    case VK_NUMPAD8:   return InputCode::Numpad8;
    case VK_NUMPAD9:   return InputCode::Numpad9;

    case VK_MULTIPLY:  return InputCode::NumpadMultiply;
    case VK_ADD:       return InputCode::NumpadAdd;
    case VK_SEPARATOR: return InputCode::Unknown;        // rarely used
    case VK_SUBTRACT:  return InputCode::NumpadSubtract;
    case VK_DECIMAL:   return InputCode::NumpadDecimal;
    case VK_DIVIDE:    return InputCode::NumpadDivide;

        // Function keys
    case VK_F1:        return InputCode::F1;
    case VK_F2:        return InputCode::F2;
    case VK_F3:        return InputCode::F3;
    case VK_F4:        return InputCode::F4;
    case VK_F5:        return InputCode::F5;
    case VK_F6:        return InputCode::F6;
    case VK_F7:        return InputCode::F7;
    case VK_F8:        return InputCode::F8;
    case VK_F9:        return InputCode::F9;
    case VK_F10:       return InputCode::F10;
    case VK_F11:       return InputCode::F11;
    case VK_F12:       return InputCode::F12;
    case VK_F13:       return InputCode::F13;
    case VK_F14:       return InputCode::F14;
    case VK_F15:       return InputCode::F15;
    case VK_F16:       return InputCode::F16;
    case VK_F17:       return InputCode::F17;
    case VK_F18:       return InputCode::F18;
    case VK_F19:       return InputCode::F19;
    case VK_F20:       return InputCode::F20;
    case VK_F21:       return InputCode::F21;
    case VK_F22:       return InputCode::F22;
    case VK_F23:       return InputCode::F23;
    case VK_F24:       return InputCode::F24;

    case VK_NUMLOCK:   return InputCode::NumLock;
    case VK_SCROLL:    return InputCode::ScrollLock;

        // Left/right modifiers
    case VK_LSHIFT:    return InputCode::LeftShift;
    case VK_RSHIFT:    return InputCode::RightShift;
    case VK_LCONTROL:  return InputCode::LeftCtrl;
    case VK_RCONTROL:  return InputCode::RightCtrl;
    case VK_LMENU:     return InputCode::LeftAlt;
    case VK_RMENU:     return InputCode::RightAlt;

        // Browser keys
    case VK_BROWSER_BACK:      return InputCode::BrowserBack;
    case VK_BROWSER_FORWARD:   return InputCode::BrowserForward;
    case VK_BROWSER_REFRESH:   return InputCode::BrowserRefresh;
    case VK_BROWSER_STOP:      return InputCode::BrowserStop;
    case VK_BROWSER_SEARCH:    return InputCode::BrowserSearch;
    case VK_BROWSER_FAVORITES: return InputCode::BrowserFavorites;
    case VK_BROWSER_HOME:      return InputCode::BrowserHome;

        // Volume / media
    case VK_VOLUME_MUTE:       return InputCode::VolumeMute;
    case VK_VOLUME_DOWN:       return InputCode::VolumeDown;
    case VK_VOLUME_UP:         return InputCode::VolumeUp;
    case VK_MEDIA_NEXT_TRACK:  return InputCode::MediaNextTrack;
    case VK_MEDIA_PREV_TRACK:  return InputCode::MediaPrevTrack;
    case VK_MEDIA_STOP:        return InputCode::MediaStop;
    case VK_MEDIA_PLAY_PAUSE:  return InputCode::MediaPlayPause;

        // App / launch keys
    case VK_LAUNCH_MAIL:       return InputCode::Mail;
    case VK_LAUNCH_MEDIA_SELECT:return InputCode::MediaSelect;
    case VK_LAUNCH_APP1:       return InputCode::Computer;
    case VK_LAUNCH_APP2:       return InputCode::Calculator;

        // OEM punctuation (US layout positions)
    case VK_OEM_1:     return InputCode::Semicolon;   // ;:
    case VK_OEM_PLUS:  return InputCode::Equal;       // =+
    case VK_OEM_COMMA: return InputCode::Comma;       // ,<
    case VK_OEM_MINUS: return InputCode::Minus;       // -_
    case VK_OEM_PERIOD:return InputCode::Period;      // .>
    case VK_OEM_2:     return InputCode::Slash;       // /?
    case VK_OEM_3:     return InputCode::Grave;       // `~
    case VK_OEM_4:     return InputCode::LeftBracket; // [{
    case VK_OEM_5:     return InputCode::Backslash;   // \|
    case VK_OEM_6:     return InputCode::RightBracket;// ]}
    case VK_OEM_7:     return InputCode::Apostrophe;  // '"
    case VK_OEM_102:   return InputCode::IntlBackslash; // extra ISO key near left Shift

    default:
        return InputCode::Unknown;
    }
}

// InputCode -> Windows VK
// Returns 0 if there is no VK mapping (you probably want to ignore those).
inline int toWinVk(InputCode code)
{
    switch (code)
    {
        // Basic control / navigation
    case InputCode::Backspace:      return VK_BACK;
    case InputCode::Tab:            return VK_TAB;
    case InputCode::Enter:          return VK_RETURN;
    case InputCode::Pause:          return VK_PAUSE;
    case InputCode::CapsLock:       return VK_CAPITAL;
    case InputCode::Escape:         return VK_ESCAPE;
    case InputCode::Space:          return VK_SPACE;
    case InputCode::PageUp:         return VK_PRIOR;
    case InputCode::PageDown:       return VK_NEXT;
    case InputCode::End:            return VK_END;
    case InputCode::Home:           return VK_HOME;
    case InputCode::ArrowLeft:      return VK_LEFT;
    case InputCode::ArrowUp:        return VK_UP;
    case InputCode::ArrowRight:     return VK_RIGHT;
    case InputCode::ArrowDown:      return VK_DOWN;
    case InputCode::PrintScreen:    return VK_SNAPSHOT;
    case InputCode::Insert:         return VK_INSERT;
    case InputCode::Delete:         return VK_DELETE;

        // Main digit row
    case InputCode::Digit0:         return '0';
    case InputCode::Digit1:         return '1';
    case InputCode::Digit2:         return '2';
    case InputCode::Digit3:         return '3';
    case InputCode::Digit4:         return '4';
    case InputCode::Digit5:         return '5';
    case InputCode::Digit6:         return '6';
    case InputCode::Digit7:         return '7';
    case InputCode::Digit8:         return '8';
    case InputCode::Digit9:         return '9';

        // Letters
    case InputCode::A:              return 'A';
    case InputCode::B:              return 'B';
    case InputCode::C:              return 'C';
    case InputCode::D:              return 'D';
    case InputCode::E:              return 'E';
    case InputCode::F:              return 'F';
    case InputCode::G:              return 'G';
    case InputCode::H:              return 'H';
    case InputCode::I:              return 'I';
    case InputCode::J:              return 'J';
    case InputCode::K:              return 'K';
    case InputCode::L:              return 'L';
    case InputCode::M:              return 'M';
    case InputCode::N:              return 'N';
    case InputCode::O:              return 'O';
    case InputCode::P:              return 'P';
    case InputCode::Q:              return 'Q';
    case InputCode::R:              return 'R';
    case InputCode::S:              return 'S';
    case InputCode::T:              return 'T';
    case InputCode::U:              return 'U';
    case InputCode::V:              return 'V';
    case InputCode::W:              return 'W';
    case InputCode::X:              return 'X';
    case InputCode::Y:              return 'Y';
    case InputCode::Z:              return 'Z';

        // Windows / menu
    case InputCode::LeftSuper:      return VK_LWIN;
    case InputCode::RightSuper:     return VK_RWIN;
    case InputCode::Menu:           return VK_APPS;

        // Numpad
    case InputCode::Numpad0:        return VK_NUMPAD0;
    case InputCode::Numpad1:        return VK_NUMPAD1;
    case InputCode::Numpad2:        return VK_NUMPAD2;
    case InputCode::Numpad3:        return VK_NUMPAD3;
    case InputCode::Numpad4:        return VK_NUMPAD4;
    case InputCode::Numpad5:        return VK_NUMPAD5;
    case InputCode::Numpad6:        return VK_NUMPAD6;
    case InputCode::Numpad7:        return VK_NUMPAD7;
    case InputCode::Numpad8:        return VK_NUMPAD8;
    case InputCode::Numpad9:        return VK_NUMPAD9;

    case InputCode::NumpadMultiply: return VK_MULTIPLY;
    case InputCode::NumpadAdd:      return VK_ADD;
    case InputCode::NumpadSubtract: return VK_SUBTRACT;
    case InputCode::NumpadDecimal:  return VK_DECIMAL;
    case InputCode::NumpadDivide:   return VK_DIVIDE;

        // Function keys
    case InputCode::F1:             return VK_F1;
    case InputCode::F2:             return VK_F2;
    case InputCode::F3:             return VK_F3;
    case InputCode::F4:             return VK_F4;
    case InputCode::F5:             return VK_F5;
    case InputCode::F6:             return VK_F6;
    case InputCode::F7:             return VK_F7;
    case InputCode::F8:             return VK_F8;
    case InputCode::F9:             return VK_F9;
    case InputCode::F10:            return VK_F10;
    case InputCode::F11:            return VK_F11;
    case InputCode::F12:            return VK_F12;
    case InputCode::F13:            return VK_F13;
    case InputCode::F14:            return VK_F14;
    case InputCode::F15:            return VK_F15;
    case InputCode::F16:            return VK_F16;
    case InputCode::F17:            return VK_F17;
    case InputCode::F18:            return VK_F18;
    case InputCode::F19:            return VK_F19;
    case InputCode::F20:            return VK_F20;
    case InputCode::F21:            return VK_F21;
    case InputCode::F22:            return VK_F22;
    case InputCode::F23:            return VK_F23;
    case InputCode::F24:            return VK_F24;

    case InputCode::NumLock:        return VK_NUMLOCK;
    case InputCode::ScrollLock:     return VK_SCROLL;

        // Left/right modifiers
    case InputCode::LeftShift:      return VK_LSHIFT;
    case InputCode::RightShift:     return VK_RSHIFT;
    case InputCode::LeftCtrl:       return VK_LCONTROL;
    case InputCode::RightCtrl:      return VK_RCONTROL;
    case InputCode::LeftAlt:        return VK_LMENU;
    case InputCode::RightAlt:       return VK_RMENU;

        // Browser
    case InputCode::BrowserBack:        return VK_BROWSER_BACK;
    case InputCode::BrowserForward:     return VK_BROWSER_FORWARD;
    case InputCode::BrowserRefresh:     return VK_BROWSER_REFRESH;
    case InputCode::BrowserStop:        return VK_BROWSER_STOP;
    case InputCode::BrowserSearch:      return VK_BROWSER_SEARCH;
    case InputCode::BrowserFavorites:   return VK_BROWSER_FAVORITES;
    case InputCode::BrowserHome:        return VK_BROWSER_HOME;

        // Volume / media
    case InputCode::VolumeMute:         return VK_VOLUME_MUTE;
    case InputCode::VolumeDown:         return VK_VOLUME_DOWN;
    case InputCode::VolumeUp:           return VK_VOLUME_UP;
    case InputCode::MediaNextTrack:     return VK_MEDIA_NEXT_TRACK;
    case InputCode::MediaPrevTrack:     return VK_MEDIA_PREV_TRACK;
    case InputCode::MediaStop:          return VK_MEDIA_STOP;
    case InputCode::MediaPlayPause:     return VK_MEDIA_PLAY_PAUSE;

        // Launch / app
    case InputCode::Mail:               return VK_LAUNCH_MAIL;
    case InputCode::MediaSelect:        return VK_LAUNCH_MEDIA_SELECT;
    case InputCode::Computer:           return VK_LAUNCH_APP1;
    case InputCode::Calculator:         return VK_LAUNCH_APP2;

        // OEM punctuation (US layout positions)
    case InputCode::Semicolon:          return VK_OEM_1;
    case InputCode::Equal:              return VK_OEM_PLUS;
    case InputCode::Comma:              return VK_OEM_COMMA;
    case InputCode::Minus:              return VK_OEM_MINUS;
    case InputCode::Period:             return VK_OEM_PERIOD;
    case InputCode::Slash:              return VK_OEM_2;
    case InputCode::Grave:              return VK_OEM_3;
    case InputCode::LeftBracket:        return VK_OEM_4;
    case InputCode::Backslash:          return VK_OEM_5;
    case InputCode::RightBracket:       return VK_OEM_6;
    case InputCode::Apostrophe:         return VK_OEM_7;
    case InputCode::IntlBackslash:      return VK_OEM_102;

    default:
        return 0; // no mapping
    }
}
