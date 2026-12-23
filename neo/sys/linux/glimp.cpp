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
#include "local.h"

// GLFW cannot tell the amount of video memory. 512 MB is the most the engine asks for and every OpenGL 3.3 card has that
idCVar sys_videoRam( "sys_videoRam", "0", CVAR_SYSTEM | CVAR_ARCHIVE | CVAR_INTEGER, "Texture memory on the video card (in megabytes) - 0: assume 512", 0, 512 );

GLFWwindow *window = NULL;

static void GLimp_ErrorCallback( int error, const char *description ) {
	common->Printf( "GLFW error 0x%x: %s\n", error, description );
}

static void GLimp_CloseCallback( GLFWwindow * ) {
	cmdSystem->BufferCommandText( CMD_EXEC_APPEND, "quit\n" );
}

static bool GLimp_InitGLFW() {
	// disable dead keys: the console key is one on many keyboards and would put an accent on the first typed letter
	setenv( "XMODIFIERS", "@im=none", 1 );
	setenv( "XCOMPOSEFILE", "/dev/null", 1 );

	glfwSetErrorCallback( GLimp_ErrorCallback );
	return glfwInit() == GLFW_TRUE;
}

/*
===============
GLimp_GetMonitor

the monitor that contains the mouse pointer
===============
*/
static GLFWmonitor *GLimp_GetMonitor() {
	// GLFW only knows the pointer position relative to a window
	glfwDefaultWindowHints();
	glfwWindowHint( GLFW_VISIBLE, GLFW_FALSE );
	glfwWindowHint( GLFW_CLIENT_API, GLFW_NO_API );
	GLFWwindow *helper = glfwCreateWindow( 1, 1, GAME_NAME, NULL, NULL );
	if ( !helper ) {
		return glfwGetPrimaryMonitor();
	}

	int windowX, windowY;
	double x, y;
	glfwGetWindowPos( helper, &windowX, &windowY );
	glfwGetCursorPos( helper, &x, &y );
	glfwDestroyWindow( helper );
	x += windowX;
	y += windowY;

	int num;
	GLFWmonitor **monitors = glfwGetMonitors( &num );
	for ( int i = 0; i < num; i++ ) {
		int monitorX, monitorY;
		glfwGetMonitorPos( monitors[i], &monitorX, &monitorY );
		const GLFWvidmode *mode = glfwGetVideoMode( monitors[i] );
		if ( mode && x >= monitorX && x < monitorX + mode->width && y >= monitorY && y < monitorY + mode->height ) {
			return monitors[i];
		}
	}

	return glfwGetPrimaryMonitor();
}

/*
===============
Sys_GetDisplayResolution
===============
*/
bool Sys_GetDisplayResolution( int *width, int *height ) {
	if ( !GLimp_InitGLFW() ) {
		return false;
	}

	GLFWmonitor *monitor = GLimp_GetMonitor();
	const GLFWvidmode *mode = monitor ? glfwGetVideoMode( monitor ) : NULL;
	if ( !mode ) {
		return false;
	}

	*width = mode->width;
	*height = mode->height;
	return true;
}

/*
===================
GLimp_Init

If there is any failure, the renderer will revert back to safe
parameters and try again.
===================
*/
bool GLimp_Init( glimpParms_t parms ) {
	common->Printf( "Initializing OpenGL display\n" );

	if ( !GLimp_InitGLFW() ) {
		return false;
	}
	common->Printf( "GLFW %s\n", glfwGetVersionString() );

	GLFWmonitor *monitor = parms.fullScreen ? GLimp_GetMonitor() : NULL;

	glfwDefaultWindowHints();
	glfwWindowHint( GLFW_RESIZABLE, GLFW_FALSE );
	// keep the game visible while working on another monitor
	glfwWindowHint( GLFW_AUTO_ICONIFY, GLFW_FALSE );
	glfwWindowHint( GLFW_ALPHA_BITS, 8 );
	glfwWindowHint( GLFW_DEPTH_BITS, 24 );
	glfwWindowHint( GLFW_STENCIL_BITS, 8 );
	glfwWindowHint( GLFW_OPENGL_DEBUG_CONTEXT, parms.debug );
	if ( parms.coreProfile ) {
		glfwWindowHint( GLFW_CONTEXT_VERSION_MAJOR, parms.majorVersion );
		glfwWindowHint( GLFW_CONTEXT_VERSION_MINOR, parms.minorVersion );
		glfwWindowHint( GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE );
	}
	if ( monitor ) {
		// GLFW picks the highest refresh rate by default, stay with the one of the desktop
		const GLFWvidmode *mode = glfwGetVideoMode( monitor );
		glfwWindowHint( GLFW_REFRESH_RATE, parms.displayHz > 0 ? parms.displayHz : mode->refreshRate );
	}

	window = glfwCreateWindow( parms.width, parms.height, GAME_NAME, monitor, NULL );
	if ( !window ) {
		common->Printf( "failed to create window\n" );
		return false;
	}
	glfwSetWindowCloseCallback( window, GLimp_CloseCallback );
	// nobody else does this without a window manager
	glfwFocusWindow( window );
	glfwMakeContextCurrent( window );

	glewExperimental = GL_TRUE;
	if ( glewInit() != GLEW_OK ) {
		common->Printf( "failed to initialize glew\n" );
		GLimp_Shutdown();
		return false;
	}
	common->Printf( "GL_RENDERER: %s\n", (const char *)glGetString( GL_RENDERER ) );

	if ( monitor ) {
		// GLFW uses the closest video mode if the monitor does not support the requested size
		const GLFWvidmode *mode = glfwGetVideoMode( monitor );
		int x, y;
		glfwGetMonitorPos( monitor, &x, &y );
		common->Printf( "Fullscreen on %s: %dx%d at %d,%d, %d hz\n", glfwGetMonitorName( monitor ), mode->width, mode->height, x, y, mode->refreshRate );
		glConfig.windowWidth = mode->width;
		glConfig.windowHeight = mode->height;
	}

	glConfig.colorBits = 24;
	glConfig.depthBits = 24;
	glConfig.stencilBits = 8;
	glConfig.isFullscreen = parms.fullScreen;

	r_swapInterval.SetModified();

	return true;
}

/*
===================
GLimp_SetScreenParms
===================
*/
bool GLimp_SetScreenParms( glimpParms_t parms ) {
	return true;
}

void GLimp_Shutdown() {
	// also restores the video mode
	glfwTerminate();
	window = NULL;
}

void GLimp_SwapBuffers() {
	if ( r_swapInterval.IsModified() ) {
		r_swapInterval.ClearModified();
		glfwSwapInterval( r_swapInterval.GetInteger() );
	}
	glfwSwapBuffers( window );
}

void GLimp_ActivateContext() {
	glfwMakeContextCurrent( window );
}

void GLimp_DeactivateContext() {
	glfwMakeContextCurrent( NULL );
}

/*
================
Sys_GetVideoRam
returns in megabytes
================
*/
int Sys_GetVideoRam( void ) {
	return sys_videoRam.GetInteger() ? sys_videoRam.GetInteger() : 512;
}
