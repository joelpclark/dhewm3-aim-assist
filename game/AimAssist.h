/*
===========================================================================

Doom 3 BFG Edition GPL Source Code
Copyright (C) 1993-2012 id Software LLC, a ZeniMax Media company.

This file is part of the Doom 3 BFG Edition GPL Source Code ("Doom 3 BFG Edition Source Code").  

Doom 3 BFG Edition Source Code is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Doom 3 BFG Edition Source Code is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Doom 3 BFG Edition Source Code.  If not, see <http://www.gnu.org/licenses/>.

In addition, the Doom 3 BFG Edition Source Code is also subject to certain additional terms. You should have received a copy of these additional terms immediately following the terms and conditions of the GNU General Public License which accompanied the Doom 3 BFG Edition Source Code.  If not, please request a copy in writing from id Software at the address below.

If you have questions concerning this license or the applicable additional terms, you may contact in writing id Software LLC, c/o ZeniMax Media Inc., Suite 120, Rockville, Maryland 20850 USA.

===========================================================================
*/

#ifndef __GAME_AIMASSIST_H__
#define __GAME_AIMASSIST_H__

/*
===============================================================================

	Controller aim assist for dhewm3, in two styles:
	- BFG: adapted from the source code of Doom 3 BFG Edition
	- Xbox: rebuilt from the behaviour of the original Xbox version, see
	  AimAssistMath.h and docs/XBOX.md

	dhewm3 turns the stick into view angles before the game code sees them, so
	the assist works on the change of the angles in the usercmd instead of on
	the stick itself. All of it goes into the player's delta view angles.

	Nothing here is saved, so savegames stay compatible with the base game.

===============================================================================
*/

#include "AimAssistMath.h"

class idPlayer;
class idAI;

typedef enum {
	AIMASSIST_OFF = 0,
	AIMASSIST_BFG,
	AIMASSIST_XBOX,
	AIMASSIST_NUM_MODES
} aimAssistMode_t;

class idAimAssist {
public:
						idAimAssist( void );

						// call after spawning and after loading a savegame
	void				Init( idPlayer *player );

						// adjusts the delta view angles for this frame's look input,
						// call right before the view angles are calculated from them
	void				AdjustLook( const usercmd_t &cmd, idAngles &deltaViewAngles );

						// finds the target for the next call of AdjustLook,
						// call after the view of this frame is known
	void				Update( void );

						// console command to switch to the next mode
	static void			CycleMode_f( const idCmdArgs &args );

						// call before the game library is unloaded
	static void			Shutdown( void );

private:
	idPlayer *			player;

	short				lastCmdAngles[3];	// look input of the previous call
	short				lastMouseX;
	short				lastMouseY;
	int					lastFrame;			// frame of the previous call, -1 if there was none
	unsigned int		lastTime;			// real time of the previous call
	int					tickMsec;			// real time between the last two calls
	LookSpeed			lookSpeed;
	bool				usingMouse;			// the mouse was the last device used to look around

	idVec3				viewPos;
	idMat3				viewAxis;

	float				frictionScalar;		// scales the look input
	idAngles			angleCorrection;	// added to the view

	// what Update found, used by the next AdjustLook
	float				xboxScale;			// scale of the look input
	bool				xboxInLockRadius;
	float				xboxTargetYaw;		// yaw of the direction to the target
	float				xboxToTargetPitch;	// from the view to the target
	int					xboxSideYaw;		// 1 or -1, which way the target is on the screen
	int					xboxSidePitch;
	bool				xboxOldTarget;		// nothing was hit since then, so it's still the last target

	// the original measures on the last drawn screen, so keep the views of the last 1/30 second
	enum { NUM_XBOX_VIEWS = 2 };
	idVec3				xboxViewPos[NUM_XBOX_VIEWS];
	idMat3				xboxViewAxis[NUM_XBOX_VIEWS];
	float				xboxViewFov[NUM_XBOX_VIEWS];
	int					numXboxViews;

	bool				xboxLocked;			// the hard lock was active in the previous call
	bool				xboxStrafing;		// same, with the higher speed for strafing

	bool				UpdateInput( const usercmd_t &cmd, idAngles &look );
	bool				IsAllowed( void ) const;
	void				Assist( const usercmd_t &cmd, const idAngles &look );
	void				LogLevel( void ) const;
	void				LogTick( void ) const;

	void				UpdateBFG( void );
	idActor *			FindTarget( idVec3 &targetPos ) const;
	float				ComputeScore( const idVec3 &targetPos ) const;
	bool				IsVisible( const idActor *actor, const idVec3 &targetPos ) const;
	void				ComputeTargetPos( const idActor *actor, idVec3 &primaryPos, idVec3 &secondaryPos ) const;
	float				DistanceFromAim( const idVec3 &targetPos ) const;
	float				ComputeFrictionRadius( float distanceToTarget ) const;
	void				UpdateFriction( const idVec3 &targetPos );
	void				UpdateAdhesion( const idVec3 &targetPos );

	void				UpdateXbox( const usercmd_t &cmd, const idAngles &look );
	void				XboxClearTarget( void );
	void				XboxFindTarget( void );
	idEntity *			XboxTrace( const idVec3 &start, const idVec3 &end ) const;
	void				XboxAimPoint( idAI *ai, idVec3 &targetPos ) const;
	bool				XboxCanLock( const usercmd_t &cmd ) const;
};

#endif /* !__GAME_AIMASSIST_H__ */
