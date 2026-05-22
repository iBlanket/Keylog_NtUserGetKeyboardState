//
// Ive had to do quite a bit of low level windows gdi shit for some work recently.
// I discovered some unrelated things I found interesting. 
// Im too tired to do a proper explanation of this but its basically just a pretty unique 'global' keyboard/mouse monitor.
//
#include <phnt_windows.h>
#include <phnt.h>
#include <stdio.h>

LPCSTR GetVkCodeString(WORD wVkCode);

//
// main
//
int main() {

    /* == Get exports from win32u ( this uses NtUserGetKeyboardInputThreadId found only in 25h2 ) == */
    
    HMODULE hUser32 = LoadLibraryW(L"user32.dll");
    HMODULE hWin32u = GetModuleHandleW(L"win32u.dll");

    NTSTATUS(NTAPI * pNtUserAttachThreadInput)(ULONG, ULONG, BOOL) = GetProcAddress(hWin32u, "NtUserAttachThreadInput");
    if (!pNtUserAttachThreadInput) {
        __debugbreak();
        return 0;
    }

    BOOL(NTAPI * pNtUserGetKeyboardState)(PBYTE) = GetProcAddress(hWin32u, "NtUserGetKeyboardState");
    if (!pNtUserGetKeyboardState) {
        __debugbreak();
        return 0;
    }

    DWORD(NTAPI* pNtUserGetKeyboardInputThreadId)(VOID) = GetProcAddress(hWin32u, "NtUserGetKeyboardInputThreadId");
    if (!pNtUserGetKeyboardInputThreadId) {
        MessageBoxW(NULL, L"Failed to find NtUserGetKeyboardInputThreadId\n\nNtUserGetKeyboardInputThreadId was added recently (Windows 11 and Server 25H2). Your Windows version likely does not have it, run winver.", L"REQUIRES WINDOWS 25H2", MB_OK | MB_ICONERROR);
        __debugbreak();
        return 0;
    }

    /* ==  == */

    DWORD dwOldForegroundPid = (DWORD)NtCurrentTeb()->ClientId.UniqueProcess; // this doesnt matter
    DWORD dwKbdMonitorTid = (DWORD)NtCurrentTeb()->ClientId.UniqueThread;

    // keyboard states see: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getkeyboardstate
    BYTE KbdState[256];
    BYTE OldKbdState[256];

    while (1) {

        /* Attach to thread input queue for foreground process ( not needed, u could target specified pids or windows if u change the code )*/
        {

            // every time kusershareddata's foreground process id changes
            DWORD dwNewForegroundPid = USER_SHARED_DATA->ConsoleSessionForegroundProcessId;
            if (dwNewForegroundPid != dwOldForegroundPid) {

                // get keyboard input thread so we can attach
                DWORD dwNewKbdInputTid = pNtUserGetKeyboardInputThreadId();

                // attach our thread to the targets thread input queue
                NTSTATUS lResultAttachThdInput = pNtUserAttachThreadInput(dwKbdMonitorTid, dwNewKbdInputTid, TRUE);
                if (!NT_SUCCESS(lResultAttachThdInput)) {
                    DebugBreak();
                }

                // update foreground pid
                dwOldForegroundPid = dwNewForegroundPid;

                // clear the old keyboard state
                ZeroMemory(OldKbdState, sizeof(OldKbdState));
            }
        }

        /* call GetKeyboardState and check for keys down */
        {
            BOOL Result = pNtUserGetKeyboardState(KbdState);
            if (Result == FALSE) {
                __debugbreak();
            }

            // check all keys (vk codes are from 0-255)
            for (WORD wVkCode = 0; wVkCode < 256; wVkCode++) {
                
                // was the key just pressed see: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getkeyboardstate
                if (KbdState[wVkCode] & 0x80 && !(OldKbdState[wVkCode] & 0x80)) {

                    LPCSTR szKeyName = GetVkCodeString(wVkCode);

                    // what a beautiful command line! :D
                    if ((wVkCode >= 'a' && wVkCode <= 'z') ||
                        (wVkCode >= 'A' && wVkCode <= 'Z') ||
                        (wVkCode >= '0' && wVkCode <= '9')) {
                        printf("%s", szKeyName);
                    }
                    else {
                        printf(" %s\n", szKeyName);
                    }
                }

            }

            // store old keys
            CopyMemory(OldKbdState, KbdState, sizeof(OldKbdState));
        }

    }

    return 0;
}

//
// GetVkCodeString
//   dont reuse this anywhere else pls its awful and just for the test.
//
LPCSTR GetVkCodeString(WORD wVkCode) {
    switch (wVkCode) {
    case '0': return "0";
    case '1': return "1";
    case '2': return "2";
    case '3': return "3";
    case '4': return "4";
    case '5': return "5";
    case '6': return "6";
    case '7': return "7";
    case '8': return "8";
    case '9': return "9";
    case 'A': return "A";
    case 'B': return "B";
    case 'C': return "C";
    case 'D': return "D";
    case 'E': return "E";
    case 'F': return "F";
    case 'G': return "G";
    case 'H': return "H";
    case 'I': return "I";
    case 'J': return "J";
    case 'K': return "K";
    case 'L': return "L";
    case 'M': return "M";
    case 'N': return "N";
    case 'O': return "O";
    case 'P': return "P";
    case 'Q': return "Q";
    case 'R': return "R";
    case 'S': return "S";
    case 'T': return "T";
    case 'U': return "U";
    case 'V': return "V";
    case 'W': return "W";
    case 'X': return "X";
    case 'Y': return "Y";
    case 'Z': return "Z";
    case VK_LBUTTON: return "LMB";
    case VK_RBUTTON: return "RMB";
    case VK_CANCEL: return "BRK";
    case VK_MBUTTON: return "MMB";
    case VK_XBUTTON1: return "MX1";
    case VK_XBUTTON2: return "MX2";
    case VK_BACK: return "BKSP";
    case VK_TAB: return "TAB";
    case VK_CLEAR: return "CLR";
    case VK_RETURN: return "ENT";
    case VK_SHIFT: return "SHFT";
    case VK_CONTROL: return "CTRL";
    case VK_MENU: return "ALT";
    case VK_PAUSE: return "PAUS";
    case VK_CAPITAL: return "CAPS";
    case VK_ESCAPE: return "ESC";
    case VK_SPACE: return "SPC";
    case VK_PRIOR: return "PGUP";
    case VK_NEXT: return "PGDN";
    case VK_END: return "END";
    case VK_HOME: return "HOME";
    case VK_LEFT: return "LEFT";
    case VK_UP: return "UP";
    case VK_RIGHT: return "RGHT";
    case VK_DOWN: return "DOWN";
    case VK_SELECT: return "SEL";
    case VK_PRINT: return "PRNT";
    case VK_EXECUTE: return "EXEC";
    case VK_SNAPSHOT: return "PRSC";
    case VK_INSERT: return "INS";
    case VK_DELETE: return "DEL";
    case VK_HELP: return "HELP";
    case VK_LWIN: return "LWIN";
    case VK_RWIN: return "RWIN";
    case VK_APPS: return "APPS";
    case VK_SLEEP: return "SLP";
    case VK_NUMPAD0: return "NP0";
    case VK_NUMPAD1: return "NP1";
    case VK_NUMPAD2: return "NP2";
    case VK_NUMPAD3: return "NP3";
    case VK_NUMPAD4: return "NP4";
    case VK_NUMPAD5: return "NP5";
    case VK_NUMPAD6: return "NP6";
    case VK_NUMPAD7: return "NP7";
    case VK_NUMPAD8: return "NP8";
    case VK_NUMPAD9: return "NP9";
    case VK_MULTIPLY: return "NP*";
    case VK_ADD: return "NP+";
    case VK_SEPARATOR: return "SEP";
    case VK_SUBTRACT: return "NP-";
    case VK_DECIMAL: return "NP.";
    case VK_DIVIDE: return "NP/";
    case VK_F1: return "F1";
    case VK_F2: return "F2";
    case VK_F3: return "F3";
    case VK_F4: return "F4";
    case VK_F5: return "F5";
    case VK_F6: return "F6";
    case VK_F7: return "F7";
    case VK_F8: return "F8";
    case VK_F9: return "F9";
    case VK_F10: return "F10";
    case VK_F11: return "F11";
    case VK_F12: return "F12";
    case VK_F13: return "F13";
    case VK_F14: return "F14";
    case VK_F15: return "F15";
    case VK_F16: return "F16";
    case VK_F17: return "F17";
    case VK_F18: return "F18";
    case VK_F19: return "F19";
    case VK_F20: return "F20";
    case VK_F21: return "F21";
    case VK_F22: return "F22";
    case VK_F23: return "F23";
    case VK_F24: return "F24";
    case VK_NUMLOCK: return "NUM";
    case VK_SCROLL: return "SCRL";
    case VK_LSHIFT: return "LSHF";
    case VK_RSHIFT: return "RSHF";
    case VK_LCONTROL: return "LCTL";
    case VK_RCONTROL: return "RCTL";
    case VK_LMENU: return "LALT";
    case VK_RMENU: return "RALT";
    case VK_BROWSER_BACK: return "WBCK";
    case VK_BROWSER_FORWARD: return "WFWD";
    case VK_BROWSER_REFRESH: return "WRFS";
    case VK_BROWSER_STOP: return "WSTP";
    case VK_BROWSER_SEARCH: return "WSCH";
    case VK_BROWSER_FAVORITES: return "WFAV";
    case VK_BROWSER_HOME: return "WHOM";
    case VK_VOLUME_MUTE: return "MUTE";
    case VK_VOLUME_DOWN: return "VOL-";
    case VK_VOLUME_UP: return "VOL+";
    case VK_MEDIA_NEXT_TRACK: return "NEXT";
    case VK_MEDIA_PREV_TRACK: return "PREV";
    case VK_MEDIA_STOP: return "MSTP";
    case VK_MEDIA_PLAY_PAUSE: return "PLAY";
    case VK_LAUNCH_MAIL: return "MAIL";
    case VK_LAUNCH_MEDIA_SELECT: return "MSEL";
    case VK_LAUNCH_APP1: return "APP1";
    case VK_LAUNCH_APP2: return "APP2";
    case VK_OEM_1: return ";";
    case VK_OEM_PLUS: return "=";
    case VK_OEM_COMMA: return ",";
    case VK_OEM_MINUS: return "-";
    case VK_OEM_PERIOD: return ".";
    case VK_OEM_2: return "/";
    case VK_OEM_3: return "`";
    case VK_OEM_4: return "[";
    case VK_OEM_5: return "\\";
    case VK_OEM_6: return "]";
    case VK_OEM_7: return "'";
    default: return "UNK";
    }
}
