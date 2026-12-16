/*
===========================================================================

Doom 3 GPL Source Code
Copyright (C) 1999-2011 id Software LLC, a ZeniMax Media company.
Copyright (C) 2020 Johannes Ohlemacher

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
#pragma hdrstop

#include "RenderCamera.h"
#include "../../renderer/tr_local.h"
#include "../../renderer/RenderMatrix.h"

void fhRenderCamera::UpdateVectors() {
	angles[PITCH] = idMath::ClampFloat( -85, 85, angles[PITCH] );

	// the editor uses the opposite pitch convention of the game
	rotationMatrix = idAngles( -angles.pitch, angles.yaw, angles.roll ).ToMat3();

	// the view vectors are the rows of the view matrix (column major), so they always match what is drawn
	const fhRenderMatrix view = CreateViewMatrix();
	for ( int i = 0; i < 3; i++ ) {
		vright[i] = view[i * 4 + 0];
		vup[i] = view[i * 4 + 1];
		vpn[i] = -view[i * 4 + 2];
	}
	vright.Normalize();
	vup.Normalize();
	vpn.Normalize();

	// the movement vectors are kept 2d
	const float yaw = DEG2RAD( angles[YAW] );
	forward = idVec3( idMath::Cos( yaw ), idMath::Sin( yaw ), 0 );
	right = idVec3( forward.y, -forward.x, 0 );
}

fhRenderMatrix fhRenderCamera::CreateViewMatrix() const {
	joGLMatrixStack stack;
	stack.Rotate( -90.0f, 1.f, 0.f, 0.f ); // put Z going up
	stack.Rotate( 90.0f, 0.f, 0.f, 1.f );  // put Z going up
	stack.Rotate( angles[PITCH], 0, 1, 0 );
	stack.Rotate( -angles[YAW], 0, 0, 1 );
	stack.Translate( -origin[0], -origin[1], -origin[2] );

	float m[16];
	stack.Get( m );
	return fhRenderMatrix( m );
}

idVec3 fhRenderCamera::GetRayFromPoint( float r, float u ) const {
	const idVec3 dir = vpn + vright * r + vup * u;
	return dir.Normalized();
}
