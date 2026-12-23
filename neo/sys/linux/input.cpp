/*
===========================================================================

Doom 3 GPL Source Code
Copyright (C) 1999-2011 id Software LLC, a ZeniMax Media company.

This file is part of the Doom 3 GPL Source Code (?Doom 3 Source Code?).

Doom 3 Source Code is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Doom 3 Source Code is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Doom 3 Source Code.  If not, see <http://www.gnu.org/licenses/>.

In addition, the Doom 3 Source Code is also subject to certain additional terms. You should have received a copy of these additional terms immediately following the terms and conditions of the GNU General Public License which accompanied the Doom 3 Source Code.  If not, please request a copy in writing from id Software at the address below.

If you have questions concerning this license or the applicable additional terms, you may contact in writing id Software LLC, c/o ZeniMax Media Inc., Suite 120, Rockville, Maryland 20850 USA.

===========================================================================
*/
#include "../../idlib/precompiled.h"
#include "../../idlib/precompiled.h"
#include "../../renderer/tr_local.h"
#include "../posix/posix_public.h"
#include "local.h"

idCVar in_nograb( "in_nograb", "0", CVAR_SYSTEM | CVAR_NOCHEAT, "never capture the mouse in windowed mode" );

// decides if we ignore mouse movement
static bool mouseActive = false;
static bool windowFocused = false;

// the last pressed key, its character event follows directly
static int lastKey = 0;

// movement since the last mouse event, raw motion can be fractional
static double mouseX, mouseY;
static double mouseDx, mouseDy;

static bool IsLetter( int c ) {
	return c >= 'a' && c <= 'z';
}

/*
=================
IN_MapKey

letters follow the keyboard layout, all other keys are bound by their position on an US keyboard
=================
*/
static int IN_MapKey( int key, int scancode ) {
	if ( key >= GLFW_KEY_F1 && key <= GLFW_KEY_F12 ) {
		return K_F1 + ( key - GLFW_KEY_F1 );
	}
	if ( key >= GLFW_KEY_F13 && key <= GLFW_KEY_F15 ) {
		return K_F13 + ( key - GLFW_KEY_F13 );
	}

	switch ( key ) {
		case GLFW_KEY_UNKNOWN:			return 0;
		case GLFW_KEY_SPACE:			return K_SPACE;
		case GLFW_KEY_WORLD_1:
		case GLFW_KEY_WORLD_2:			return '\\';
		case GLFW_KEY_ESCAPE:			return K_ESCAPE;
		case GLFW_KEY_ENTER:			return K_ENTER;
		case GLFW_KEY_TAB:				return K_TAB;
		case GLFW_KEY_BACKSPACE:		return K_BACKSPACE;
		case GLFW_KEY_INSERT:			return K_INS;
		case GLFW_KEY_DELETE:			return K_DEL;
		case GLFW_KEY_RIGHT:			return K_RIGHTARROW;
		case GLFW_KEY_LEFT:				return K_LEFTARROW;
		case GLFW_KEY_DOWN:				return K_DOWNARROW;
		case GLFW_KEY_UP:				return K_UPARROW;
		case GLFW_KEY_PAGE_UP:			return K_PGUP;
		case GLFW_KEY_PAGE_DOWN:		return K_PGDN;
		case GLFW_KEY_HOME:				return K_HOME;
		case GLFW_KEY_END:				return K_END;
		case GLFW_KEY_CAPS_LOCK:		return K_CAPSLOCK;
		case GLFW_KEY_SCROLL_LOCK:		return K_SCROLL;
		case GLFW_KEY_NUM_LOCK:			return K_KP_NUMLOCK;
		case GLFW_KEY_PRINT_SCREEN:		return K_PRINT_SCR;
		case GLFW_KEY_PAUSE:			return K_PAUSE;
		case GLFW_KEY_KP_0:				return K_KP_INS;
		case GLFW_KEY_KP_1:				return K_KP_END;
		case GLFW_KEY_KP_2:				return K_KP_DOWNARROW;
		case GLFW_KEY_KP_3:				return K_KP_PGDN;
		case GLFW_KEY_KP_4:				return K_KP_LEFTARROW;
		case GLFW_KEY_KP_5:				return K_KP_5;
		case GLFW_KEY_KP_6:				return K_KP_RIGHTARROW;
		case GLFW_KEY_KP_7:				return K_KP_HOME;
		case GLFW_KEY_KP_8:				return K_KP_UPARROW;
		case GLFW_KEY_KP_9:				return K_KP_PGUP;
		case GLFW_KEY_KP_DECIMAL:		return K_KP_DEL;
		case GLFW_KEY_KP_DIVIDE:		return K_KP_SLASH;
		case GLFW_KEY_KP_MULTIPLY:		return K_KP_STAR;
		case GLFW_KEY_KP_SUBTRACT:		return K_KP_MINUS;
		case GLFW_KEY_KP_ADD:			return K_KP_PLUS;
		case GLFW_KEY_KP_ENTER:			return K_KP_ENTER;
		case GLFW_KEY_KP_EQUAL:			return K_KP_EQUALS;
		case GLFW_KEY_LEFT_SHIFT:
		case GLFW_KEY_RIGHT_SHIFT:		return K_SHIFT;
		case GLFW_KEY_LEFT_CONTROL:
		case GLFW_KEY_RIGHT_CONTROL:	return K_CTRL;
		case GLFW_KEY_LEFT_ALT:			return K_ALT;
		case GLFW_KEY_RIGHT_ALT:		return K_RIGHT_ALT;
		case GLFW_KEY_LEFT_SUPER:		return K_LWIN;
		case GLFW_KEY_RIGHT_SUPER:		return K_RWIN;
		case GLFW_KEY_MENU:				return K_MENU;
	}

	if ( key > GLFW_KEY_GRAVE_ACCENT ) {
		return 0;
	}

	const char *name = glfwGetKeyName( key, scancode );
	if ( name && IsLetter( name[0] ) && !name[1] ) {
		return name[0];
	}
	// all remaining GLFW keys are upper case ascii
	return idStr::ToLower( key );
}

static void IN_KeyCallback( GLFWwindow *, int glfwKey, int scancode, int action, int mods ) {
	const int key = IN_MapKey( glfwKey, scancode );
	if ( !key ) {
		return;
	}

	// GLFW reports printable characters only, but edit fields expect control characters as well
	int controlChar = 0;
	if ( key == K_ENTER || key == K_KP_ENTER ) {
		controlChar = '\r';
	} else if ( key == K_BACKSPACE ) {
		controlChar = '\b';
	} else if ( key == K_TAB || key == K_ESCAPE ) {
		controlChar = key;
	} else if ( ( mods & GLFW_MOD_CONTROL ) && IsLetter( key ) ) {
		controlChar = key - 'a' + 1;
	}

	if ( action != GLFW_RELEASE ) {
		lastKey = key;
	}

	if ( action != GLFW_REPEAT ) {
		Posix_QueEvent( SE_KEY, key, action == GLFW_PRESS, 0, NULL );
		Posix_AddKeyboardPollEvent( key, action == GLFW_PRESS );
	} else if ( key > 127 ) {
		// all other keys repeat as characters
		Posix_QueEvent( SE_KEY, key, true, 0, NULL );
	}

	if ( controlChar && action != GLFW_RELEASE ) {
		Posix_QueEvent( SE_CHAR, controlChar, 0, 0, NULL );
	}
}

static void IN_CharCallback( GLFWwindow *, unsigned int codepoint ) {
	// never send the console key as a character, it is not '`' on all keyboards
	if ( lastKey == Sys_GetConsoleKey( false ) ) {
		return;
	}
	// the engine uses latin-1, which matches the first 256 unicode characters
	if ( codepoint < 256 ) {
		Posix_QueEvent( SE_CHAR, codepoint, 0, 0, NULL );
	}
}

static void IN_CursorPosCallback( GLFWwindow *, double x, double y ) {
	// without focus the pointer belongs to other applications, even if it is above our window
	if ( mouseActive && windowFocused ) {
		mouseDx += x - mouseX;
		mouseDy += y - mouseY;
	}
	mouseX = x;
	mouseY = y;
}

/*
=================
IN_QueMouseMovement

there can be a lot of movements per frame, combine them to not overflow the event queues
=================
*/
static void IN_QueMouseMovement() {
	const int dx = (int)mouseDx;
	const int dy = (int)mouseDy;
	if ( !dx && !dy ) {
		return;
	}
	mouseDx -= dx;
	mouseDy -= dy;

	Posix_QueEvent( SE_MOUSE, dx, dy, 0, NULL );
	Posix_AddMousePollEvent( M_DELTAX, dx );
	Posix_AddMousePollEvent( M_DELTAY, dy );
}

static void IN_MouseButtonCallback( GLFWwindow *, int button, int action, int mods ) {
	// menus need the movement first, otherwise the click hits the old cursor position
	IN_QueMouseMovement();

	Posix_QueEvent( SE_KEY, K_MOUSE1 + button, action == GLFW_PRESS, 0, NULL );
	Posix_AddMousePollEvent( M_ACTION1 + button, action == GLFW_PRESS );
}

static void IN_ScrollCallback( GLFWwindow *, double x, double y ) {
	if ( y == 0.0 ) {
		return;
	}
	const int key = y > 0.0 ? K_MWHEELUP : K_MWHEELDOWN;
	Posix_QueEvent( SE_KEY, key, true, 0, NULL );
	Posix_QueEvent( SE_KEY, key, false, 0, NULL );
	Posix_AddMousePollEvent( M_DELTAZ, y > 0.0 ? 1 : -1 );
}

static void IN_FocusCallback( GLFWwindow *, int focused ) {
	windowFocused = focused != 0;
	glfwGetCursorPos( window, &mouseX, &mouseY );
}

/*
=================
IN_Clear_f
=================
*/
void IN_Clear_f( const idCmdArgs &args ) {
	idKeyInput::ClearStates();
}

/*
=================
Sys_InitInput
=================
*/
void Sys_InitInput( void ) {
	common->Printf( "\n------- Input Initialization -------\n" );
	cmdSystem->AddCommand( "in_clear", IN_Clear_f, CMD_FL_SYSTEM, "reset the input keys" );

	// read only, but the command line can still set it
	cvarSystem->SetCVarBool( "com_asyncInput", false );

	glfwSetKeyCallback( window, IN_KeyCallback );
	glfwSetCharCallback( window, IN_CharCallback );
	glfwSetCursorPosCallback( window, IN_CursorPosCallback );
	glfwSetMouseButtonCallback( window, IN_MouseButtonCallback );
	glfwSetScrollCallback( window, IN_ScrollCallback );
	glfwSetWindowFocusCallback( window, IN_FocusCallback );

	if ( glfwRawMouseMotionSupported() ) {
		glfwSetInputMode( window, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE );
		common->Printf( "using raw mouse motion\n" );
	} else {
		common->Printf( "raw mouse motion not supported\n" );
	}

	windowFocused = glfwGetWindowAttrib( window, GLFW_FOCUSED ) != 0;
	mouseActive = false;
	if ( glConfig.isFullscreen ) {
		Sys_GrabMouseCursor( true );
	}

	common->Printf( "------------------------------------\n" );
}

/*
=================
Sys_ShutdownInput
=================
*/
void Sys_ShutdownInput( void ) { }

/*
=================
Sys_GrabMouseCursor
=================
*/
void Sys_GrabMouseCursor( bool grabIt ) {
	if ( !window ) {
		return;
	}

	if ( glConfig.isFullscreen && !grabIt ) {
		return; // never ungrab while fullscreen
	}

	if ( grabIt == mouseActive ) {
		return;
	}

	if ( glConfig.isFullscreen || !in_nograb.GetBool() ) {
		glfwSetInputMode( window, GLFW_CURSOR, grabIt ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL );
	}
	glfwGetCursorPos( window, &mouseX, &mouseY );
	mouseDx = mouseDy = 0.0;
	mouseActive = grabIt;
}

/*
==========================
Posix_PollInput
==========================
*/
void Posix_PollInput() {
	if ( !window ) {
		return;
	}

	glfwPollEvents();
	IN_QueMouseMovement();
}

/*
===============
Sys_MapCharForKey

the character that is printed on the given key
===============
*/
unsigned char Sys_MapCharForKey( int key ) {
	if ( !window || IsLetter( key ) ) {
		return (unsigned char)key;
	}

	const char *name = glfwGetKeyName( key, 0 );
	if ( !name ) {
		return (unsigned char)key;
	}

	const unsigned char *utf8 = (const unsigned char *)name;
	if ( utf8[0] < 128 && !utf8[1] ) {
		return utf8[0];
	}
	// latin-1 characters are encoded in two bytes, starting with 0xc2 or 0xc3
	if ( ( utf8[0] == 0xc2 || utf8[0] == 0xc3 ) && !utf8[2] ) {
		return ( utf8[0] << 6 ) | ( utf8[1] & 0x3f );
	}
	return (unsigned char)key;
}

/*
================
Sys_GetClipboardData

the caller must free the result
================
*/
char *Sys_GetClipboardData( void ) {
	const char *text = window ? glfwGetClipboardString( window ) : NULL;
	if ( !text ) {
		return NULL;
	}

	// edit fields have a single line only
	const int len = strcspn( text, "\n\r\b" );
	char *data = (char *)Mem_Alloc( len + 1 );
	memcpy( data, text, len );
	data[len] = '\0';
	return data;
}

void Sys_SetClipboardData( const char *string ) {
	if ( window ) {
		glfwSetClipboardString( window, string );
	}
}
