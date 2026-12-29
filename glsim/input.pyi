from __future__ import annotations

from collections.abc import Callable
from enum import Enum, IntEnum
from typing import Any, overload

from .math import Vec2f, Vec2u

class KeyCode(IntEnum):
    UNKNOWN = 0
    RETURN = 13
    ESCAPE = 27
    BACKSPACE = 8
    TAB = 9
    SPACE = 32
    EXCLAIM = 33
    QUOTEDBL = 34
    HASH = 35
    PERCENT = 37
    DOLLAR = 36
    AMPERSAND = 38
    QUOTE = 39
    LEFTPAREN = 40
    RIGHTPAREN = 41
    ASTERISK = 42
    PLUS = 43
    COMMA = 44
    MINUS = 45
    PERIOD = 46
    SLASH = 47
    N0 = 48
    N1 = 49
    N2 = 50
    N3 = 51
    N4 = 52
    N5 = 53
    N6 = 54
    N7 = 55
    N8 = 56
    N9 = 57
    COLON = 58
    SEMICOLON = 59
    LESS = 60
    EQUALS = 61
    GREATER = 62
    QUESTION = 63
    AT = 64
    LEFTBRACKET = 91
    BACKSLASH = 92
    RIGHTBRACKET = 93
    CARET = 94
    UNDERSCORE = 95
    BACKQUOTE = 96
    A = 97
    B = 98
    C = 99
    D = 100
    E = 101
    F = 102
    G = 103
    H = 104
    I = 105
    J = 106
    K = 107
    L = 108
    M = 109
    N = 110
    O = 111
    P = 112
    Q = 113
    R = 114
    S = 115
    T = 116
    U = 117
    V = 118
    W = 119
    X = 120
    Y = 121
    Z = 122
    DELETE = 127
    CAPSLOCK = 0x40000039
    F1 = 0x4000003A
    F2 = 0x4000003B
    F3 = 0x4000003C
    F4 = 0x4000003D
    F5 = 0x4000003E
    F6 = 0x4000003F
    F7 = 0x40000040
    F8 = 0x40000041
    F9 = 0x40000042
    F10 = 0x40000043
    F11 = 0x40000044
    F12 = 0x40000045
    PRINTSCREEN = 0x40000046
    SCROLLLOCK = 0x40000047
    PAUSE = 0x40000048
    INSERT = 0x40000049
    HOME = 0x4000004A
    PAGEUP = 0x4000004B
    END = 0x4000004D
    PAGEDOWN = 0x4000004E
    ARROW_RIGHT = 0x4000004F
    ARROW_LEFT = 0x40000050
    ARROW_DOWN = 0x40000051
    ARROW_UP = 0x40000052
    NUMLOCKCLEAR = 0x40000053
    KP_DIVIDE = 0x40000054
    KP_MULTIPLY = 0x40000055
    KP_MINUS = 0x40000056
    KP_PLUS = 0x40000057
    KP_ENTER = 0x40000058
    KP_1 = 0x40000059
    KP_2 = 0x4000005A
    KP_3 = 0x4000005B
    KP_4 = 0x4000005C
    KP_5 = 0x4000005D
    KP_6 = 0x4000005E
    KP_7 = 0x4000005F
    KP_8 = 0x40000060
    KP_9 = 0x40000061
    KP_0 = 0x40000062
    KP_PERIOD = 0x40000063
    APPLICATION = 0x40000065
    POWER = 0x40000066
    KP_EQUALS = 0x40000067
    F13 = 0x40000068
    F14 = 0x40000069
    F15 = 0x4000006A
    F16 = 0x4000006B
    F17 = 0x4000006C
    F18 = 0x4000006D
    F19 = 0x4000006E
    F20 = 0x4000006F
    F21 = 0x40000070
    F22 = 0x40000071
    F23 = 0x40000072
    F24 = 0x40000073
    EXECUTE = 0x40000074
    HELP = 0x40000075
    MENU = 0x40000076
    SELECT = 0x40000077
    STOP = 0x40000078
    AGAIN = 0x40000079
    UNDO = 0x4000007A
    CUT = 0x4000007B
    COPY = 0x4000007C
    PASTE = 0x4000007D
    FIND = 0x4000007E
    MUTE = 0x4000007F
    VOLUMEUP = 0x40000080
    VOLUMEDOWN = 0x40000081
    KP_COMMA = 0x40000085
    KP_EQUALSAS400 = 0x40000086
    ALTERASE = 0x40000099
    SYSREQ = 0x4000009A
    CANCEL = 0x4000009B
    CLEAR = 0x4000009C
    PRIOR = 0x4000009D
    RETURN2 = 0x4000009E
    SEPARATOR = 0x4000009F
    OUT = 0x400000A0
    OPER = 0x400000A1
    CLEARAGAIN = 0x400000A2
    CRSEL = 0x400000A3
    EXSEL = 0x400000A4
    KP_00 = 0x400000B0
    KP_000 = 0x400000B1
    THOUSANDSSEPARATOR = 0x400000B2
    DECIMALSEPARATOR = 0x400000B3
    CURRENCYUNIT = 0x400000B4
    CURRENCYSUBUNIT = 0x400000B5
    KP_LEFTPAREN = 0x400000B6
    KP_RIGHTPAREN = 0x400000B7
    KP_LEFTBRACE = 0x400000B8
    KP_RIGHTBRACE = 0x400000B9
    KP_TAB = 0x400000BA
    KP_BACKSPACE = 0x400000BB
    KP_A = 0x400000BC
    KP_B = 0x400000BD
    KP_C = 0x400000BE
    KP_D = 0x400000BF
    KP_E = 0x400000C0
    KP_F = 0x400000C1
    KP_XOR = 0x400000C2
    KP_POWER = 0x400000C3
    KP_PERCENT = 0x400000C4
    KP_LESS = 0x400000C5
    KP_GREATER = 0x400000C6
    KP_AMPERSAND = 0x400000C7
    KP_DBLAMPERSAND = 0x400000C8
    KP_VERTICALBAR = 0x400000C9
    KP_DBLVERTICALBAR = 0x400000CA
    KP_COLON = 0x400000CB
    KP_HASH = 0x400000CC
    KP_SPACE = 0x400000CD
    KP_AT = 0x400000CE
    KP_EXCLAM = 0x400000CF
    KP_MEMSTORE = 0x400000D0
    KP_MEMRECALL = 0x400000D1
    KP_MEMCLEAR = 0x400000D2
    KP_MEMADD = 0x400000D3
    KP_MEMSUBTRACT = 0x400000D4
    KP_MEMMULTIPLY = 0x400000D5
    KP_MEMDIVIDE = 0x400000D6
    KP_PLUSMINUS = 0x400000D7
    KP_CLEAR = 0x400000D8
    KP_CLEARENTRY = 0x400000D9
    KP_BINARY = 0x400000DA
    KP_OCTAL = 0x400000DB
    KP_DECIMAL = 0x400000DC
    KP_HEXADECIMAL = 0x400000DD
    LEFT_CTRL = 0x400000E0
    LEFT_SHIFT = 0x400000E1
    LEFT_ALT = 0x400000E2
    LEFT_GUI = 0x400000E3
    RIGHT_CTRL = 0x400000E4
    RIGHT_SHIFT = 0x400000E5
    RIGHT_ALT = 0x400000E6
    RIGHT_GUI = 0x400000E7
    MODE = 0x40000101
    AUDIONEXT = 0x40000102
    AUDIOPREV = 0x40000103
    AUDIOSTOP = 0x40000104
    AUDIOPLAY = 0x40000105
    AUDIOMUTE = 0x40000106
    MEDIASELECT = 0x40000107
    WWW = 0x40000108
    MAIL = 0x40000109
    CALCULATOR = 0x4000010A
    COMPUTER = 0x4000010B
    AC_SEARCH = 0x4000010C
    AC_HOME = 0x4000010D
    AC_BACK = 0x4000010E
    AC_FORWARD = 0x4000010F
    AC_STOP = 0x40000110
    AC_REFRESH = 0x40000111
    AC_BOOKMARKS = 0x40000112
    BRIGHTNESSDOWN = 0x40000113
    BRIGHTNESSUP = 0x40000114
    DISPLAYSWITCH = 0x40000115
    KBDILLUMTOGGLE = 0x40000116
    KBDILLUMDOWN = 0x40000117
    KBDILLUMUP = 0x40000118
    EJECT = 0x40000119
    SLEEP = 0x4000011A
    APP1 = 0x4000011B
    APP2 = 0x4000011C
    AUDIOREWIND = 0x4000011D
    AUDIOFASTFORWARD = 0x4000011E
    SOFTLEFT = 0x4000011F
    SOFTRIGHT = 0x40000120
    CALL = 0x40000121
    ENDCALL = 0x40000122

class MouseButton(IntEnum):
    LEFT = 1
    MIDDLE = 2
    RIGHT = 3
    X1 = 4
    X2 = 5

class EventType(Enum):
    WINDOW_RESIZE = 0
    WINDOW_MINIMIZE = 1
    WINDOW_CLOSE = 2
    KEY_PRESS = 3
    KEY_RELEASE = 4
    KEY_TYPE = 5
    MOUSE_MOVE = 6
    MOUSE_SCROLL = 7
    MOUSE_PRESS = 8
    MOUSE_RELEASE = 9

class WindowResizeEvent:
    size: Vec2u

class WindowMinimizeEvent:
    def __init__(self) -> None: ...

class WindowCloseEvent:
    def __init__(self) -> None: ...

class KeyPressEvent:
    key_code: KeyCode

class KeyReleaseEvent:
    key_code: KeyCode

class KeyTypeEvent:
    text: str

class MouseMoveEvent:
    position: Vec2f

class MouseScrollEvent:
    offset: Vec2f

class MousePressEvent:
    button_code: MouseButton

class MouseReleaseEvent:
    button_code: MouseButton

def subscribe_event(event_type: EventType, callback: Callable[[Any], None]) -> int: ...

@overload
def unsubscribe_event(event_type: EventType) -> None: ...
@overload
def unsubscribe_event(event_type: EventType, subscription_id: int) -> None: ...

class Input:
    @staticmethod
    def init() -> None: ...
    @staticmethod
    def is_key_pressed_once(key: KeyCode) -> bool: ...
    @staticmethod
    def is_key_pressed(key: KeyCode) -> bool: ...
    @staticmethod
    def is_key_released(key: KeyCode) -> bool: ...
    @staticmethod
    def is_mouse_pressed(button: MouseButton) -> bool: ...
    @staticmethod
    def is_mouse_released(button: MouseButton) -> bool: ...
    @staticmethod
    def get_mouse_position() -> Vec2f: ...
    @staticmethod
    def get_scroll_offset() -> Vec2f: ...
