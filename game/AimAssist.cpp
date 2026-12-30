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

#include "sys/platform.h"
#include "framework/UsercmdGen.h"

#include "gamesys/SysCvar.h"
#include "ai/AI.h"
#include "AFEntity.h"
#include "Actor.h"
#include "Player.h"
#include "Game_local.h"

#include "AimAssist.h"
#include "AimAssistLog.h"

static idCVar aa_mode( "aa_mode", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_INTEGER, "controller aim assist: 0 = off, 1 = Doom 3 BFG Edition, 2 = original Xbox version", 0, AIMASSIST_NUM_MODES - 1, idCmdSystem::ArgCompletion_Integer<0,AIMASSIST_NUM_MODES-1> );
static idCVar aa_allowMouse( "aa_allowMouse", "0", CVAR_GAME | CVAR_BOOL, "also assist mouse input, for controllers that are set up to act as a mouse" );
static idCVar aa_debug( "aa_debug", "0", CVAR_GAME | CVAR_BOOL, "print what the aim assist does every frame" );

// the names and defaults of the aa_target* cvars are the ones from BFG

// selection
static idCVar aa_targetMaxDistance( "aa_targetMaxDistance", "3000", CVAR_GAME | CVAR_FLOAT, "BFG: maximum distance of a target" );

// adhesion
static idCVar aa_targetAdhesionEnable( "aa_targetAdhesionEnable", "1", CVAR_GAME | CVAR_BOOL, "BFG: pull the view towards the target while the player moves" );
static idCVar aa_targetAdhesionRadius( "aa_targetAdhesionRadius", "96", CVAR_GAME | CVAR_FLOAT, "BFG: adhesion works if the aim is this close to the target" );
static idCVar aa_targetAdhesionYawSpeedMax( "aa_targetAdhesionYawSpeedMax", "0.6", CVAR_GAME | CVAR_FLOAT, "BFG: maximum yaw per frame, before the contribution is applied" );
static idCVar aa_targetAdhesionPitchSpeedMax( "aa_targetAdhesionPitchSpeedMax", "0.6", CVAR_GAME | CVAR_FLOAT, "BFG: maximum pitch per frame, before the contribution is applied" );
static idCVar aa_targetAdhesionContributionPctMax( "aa_targetAdhesionContributionPctMax", "0.25", CVAR_GAME | CVAR_FLOAT, "BFG: maximum adhesion contribution, 0 to 1" );
static idCVar aa_targetAdhesionPlayerSpeedThreshold( "aa_targetAdhesionPlayerSpeedThreshold", "10", CVAR_GAME | CVAR_FLOAT, "BFG: adhesion only works if the player moves faster than this" );

// friction
static idCVar aa_targetFrictionEnable( "aa_targetFrictionEnable", "1", CVAR_GAME | CVAR_BOOL, "BFG: slow down looking around near the target" );
static idCVar aa_targetFrictionMaxDistance( "aa_targetFrictionMaxDistance", "1024", CVAR_GAME | CVAR_FLOAT, "BFG: the friction radius is back to its normal size at this distance" );
static idCVar aa_targetFrictionOptimalDistance( "aa_targetFrictionOptimalDistance", "768", CVAR_GAME | CVAR_FLOAT, "BFG: the friction radius is the largest at this distance" );
static idCVar aa_targetFrictionRadius( "aa_targetFrictionRadius", "96", CVAR_GAME | CVAR_FLOAT, "BFG: normal friction radius" );
static idCVar aa_targetFrictionOptimalRadius( "aa_targetFrictionOptimalRadius", "192", CVAR_GAME | CVAR_FLOAT, "BFG: friction radius at the optimal distance" );
static idCVar aa_targetFrictionMultiplierMin( "aa_targetFrictionMultiplierMin", "1", CVAR_GAME | CVAR_FLOAT, "BFG: look speed at the edge of the friction radius" );
static idCVar aa_targetFrictionMultiplierMax( "aa_targetFrictionMultiplierMax", "0.4", CVAR_GAME | CVAR_FLOAT, "BFG: look speed when aiming exactly at the target" );

// the defaults of the aa_xbox* cvars are the settings from the Xbox disc

static idCVar aa_xboxDistance( "aa_xboxDistance", "800", CVAR_GAME | CVAR_FLOAT, "Xbox: maximum distance of a target" );

// slowdown
static idCVar aa_xboxSlowdown( "aa_xboxSlowdown", "1", CVAR_GAME | CVAR_BOOL, "Xbox: slow down looking around while aiming at an enemy" );
static idCVar aa_xboxSlowdownRadius( "aa_xboxSlowdownRadius", "100", CVAR_GAME | CVAR_FLOAT, "Xbox: slow down if the enemy is this close to the crosshair, in pixels of a 640x480 screen" );
static idCVar aa_xboxSlowdownMin( "aa_xboxSlowdownMin", "0.3", CVAR_GAME | CVAR_FLOAT, "Xbox: look speed when aiming exactly at the enemy" );

// hard lock
static idCVar aa_xboxHardLock( "aa_xboxHardLock", "1", CVAR_GAME | CVAR_BOOL, "Xbox: turn the view to the enemy while firing" );
static idCVar aa_xboxLockRadius( "aa_xboxLockRadius", "50", CVAR_GAME | CVAR_FLOAT, "Xbox: lock on if the enemy is this close to the crosshair, in pixels of a 640x480 screen" );
static idCVar aa_xboxLockSpeed( "aa_xboxLockSpeed", "30", CVAR_GAME | CVAR_FLOAT, "Xbox: turn speed of the lock, in degrees per second" );
static idCVar aa_xboxLockSpeedStrafing( "aa_xboxLockSpeedStrafing", "120", CVAR_GAME | CVAR_FLOAT, "Xbox: same, while strafing without touching the look stick" );
static idCVar aa_xboxLockStickLimit( "aa_xboxLockStickLimit", "0.747", CVAR_GAME | CVAR_FLOAT, "Xbox: moving the look stick further than this breaks the lock, 0 to 1" );

static idAimAssistLog aimAssistLog;

/*
================
idAimAssist::idAimAssist
================
*/
idAimAssist::idAimAssist( void ) {
	Init( NULL );
}

/*
================
idAimAssist::Init
================
*/
void idAimAssist::Init( idPlayer *player ) {
	this->player = player;
	memset( lastCmdAngles, 0, sizeof( lastCmdAngles ) );
	lastMouseX = 0;
	lastMouseY = 0;
	lastFrame = -1;
	lastTime = 0;
	tickMsec = 0;
	lookSpeed.Clear();
	usingMouse = false;
	viewPos.Zero();
	viewAxis.Identity();
	frictionScalar = 1.0f;
	angleCorrection.Zero();
	XboxClearTarget();
	numXboxViews = 0;
	xboxLocked = false;
	xboxStrafing = false;

	if ( player != NULL && !gameLocal.isMultiplayer ) {
		LogLevel();
	}
}

/*
================
idAimAssist::Shutdown
================
*/
void idAimAssist::Shutdown( void ) {
	aimAssistLog.Close();
}

/*
================
idAimAssist::AdjustLook
================
*/
void idAimAssist::AdjustLook( const usercmd_t &cmd, idAngles &deltaViewAngles ) {
	idAngles look;

	frictionScalar = 1.0f;
	angleCorrection.Zero();

	// always track the input, so it's known when the assist gets enabled
	const bool valid = UpdateInput( cmd, look );
	if ( valid && IsAllowed() ) {
		Assist( cmd, look );
		// the engine already added the look input to the angles in the usercmd, so take back the part that's too much
		deltaViewAngles.yaw += look.yaw * ( frictionScalar - 1.0f ) + angleCorrection.yaw;
		deltaViewAngles.pitch += look.pitch * ( frictionScalar - 1.0f ) + angleCorrection.pitch;
	} else {
		xboxLocked = false;
		xboxStrafing = false;
	}

	if ( valid && !gameLocal.isMultiplayer ) {
		LogTick();
	}
}

/*
================
idAimAssist::Assist

Calculates the scale of the look input and the correction for this tick.
================
*/
void idAimAssist::Assist( const usercmd_t &cmd, const idAngles &look ) {
	player->GetViewPos( viewPos, viewAxis );

	switch( aa_mode.GetInteger() ) {
		case AIMASSIST_BFG:
			UpdateBFG();
			break;
		case AIMASSIST_XBOX:
			UpdateXbox( cmd, look );
			break;
	}

	if ( aa_debug.GetBool() ) {
		gameLocal.Printf( "aa: frame %d look %.4f %.4f scale %.4f correction %.4f %.4f lock %d\n", gameLocal.framenum,
			look.yaw, look.pitch, frictionScalar, angleCorrection.yaw, angleCorrection.pitch, xboxLocked );
	}
}

/*
================
idAimAssist::LogLevel
================
*/
void idAimAssist::LogLevel( void ) const {
	static const char *settings[] = {
		"aa_mode", "aa_allowMouse",
		"aa_targetFrictionEnable", "aa_targetFrictionMultiplierMax", "aa_targetAdhesionEnable", "aa_targetAdhesionContributionPctMax",
		"aa_xboxSlowdown", "aa_xboxSlowdownMin", "aa_xboxSlowdownRadius",
		"aa_xboxHardLock", "aa_xboxLockRadius", "aa_xboxLockSpeed", "aa_xboxLockSpeedStrafing", "aa_xboxLockStickLimit",
		"in_useGamepad", "joy_yawSpeed", "joy_pitchSpeed", "joy_deadZone", "joy_gammaLook", "joy_powerScale", "joy_dampenLook", "joy_invertLook"
	};
	idStr text;

	for ( int i = 0; i < (int)( sizeof( settings ) / sizeof( settings[0] ) ); i++ ) {
		text += va( "%s%s %s", i > 0 ? ", " : "", settings[i], cvarSystem->GetCVarString( settings[i] ) );
	}
	aimAssistLog.StartLevel( gameLocal.GetMapName(), text.c_str() );
}

/*
================
idAimAssist::LogTick
================
*/
void idAimAssist::LogTick( void ) const {
	aimAssistTick_t tick;

	tick.mode = aa_mode.GetInteger();
	tick.msec = tickMsec;
	tick.mouse = usingMouse;
	tick.lookSpeed = Max( lookSpeed.Yaw(), lookSpeed.Pitch() );
	tick.slowed = ( frictionScalar < 1.0f );
	tick.turned = ( xboxLocked || angleCorrection.yaw != 0.0f || angleCorrection.pitch != 0.0f );
	tick.locked = xboxLocked;
	tick.lockedStrafing = xboxStrafing;
	aimAssistLog.AddTick( tick );
}

/*
================
idAimAssist::CycleMode_f
================
*/
void idAimAssist::CycleMode_f( const idCmdArgs &args ) {
	static const char *names[AIMASSIST_NUM_MODES] = { "off", "BFG Edition", "Xbox" };

	const int mode = ( aa_mode.GetInteger() + 1 ) % AIMASSIST_NUM_MODES;
	aa_mode.SetInteger( mode );

	const char *message = va( "Aim assist: %s", names[mode] );
	gameLocal.Printf( "%s\n", message );

	idPlayer *player = gameLocal.GetLocalPlayer();
	if ( player != NULL && player->hud != NULL ) {
		player->hud->SetStateString( "message", message );
		player->hud->HandleNamedEvent( "Message" );
	}
}

/*
================
idAimAssist::UpdateInput

Returns false if it's unknown how much of the look input is new.
================
*/
bool idAimAssist::UpdateInput( const usercmd_t &cmd, idAngles &look ) {
	// cinematics etc. ignore the look input, so there can be gaps
	const bool valid = ( lastFrame >= 0 && gameLocal.framenum == lastFrame + 1 );
	lastFrame = gameLocal.framenum;

	// the same clock the engine uses for the stick
	const unsigned int time = sys->GetMilliseconds();
	tickMsec = (int)( time - lastTime );
	lastTime = time;

	// the subtraction wraps around like the angles do
	look.pitch = SHORT2ANGLE( (short)( cmd.angles[PITCH] - lastCmdAngles[PITCH] ) );
	look.yaw = SHORT2ANGLE( (short)( cmd.angles[YAW] - lastCmdAngles[YAW] ) );
	look.roll = 0.0f;
	for ( int i = 0; i < 3; i++ ) {
		lastCmdAngles[i] = cmd.angles[i];
	}

	// the angles don't tell where they came from, but only the mouse changes mx and my
	const bool mouseMoved = ( cmd.mx != lastMouseX || cmd.my != lastMouseY );
	lastMouseX = cmd.mx;
	lastMouseY = cmd.my;

	if ( valid ) {
		if ( mouseMoved ) {
			usingMouse = true;
		} else if ( look.yaw != 0.0f || look.pitch != 0.0f ) {
			usingMouse = false;
		}
	}

	if ( valid ) {
		lookSpeed.Add( look.yaw, look.pitch, tickMsec );
	} else {
		lookSpeed.Clear();
	}

	return valid;
}

/*
================
idAimAssist::IsAllowed
================
*/
bool idAimAssist::IsAllowed( void ) const {
	if ( aa_mode.GetInteger() == AIMASSIST_OFF || player == NULL || gameLocal.isMultiplayer ) {
		return false;
	}
	if ( usingMouse && !aa_allowMouse.GetBool() ) {
		return false;
	}
	return true;
}

/*
================
idAimAssist::UpdateBFG
================
*/
void idAimAssist::UpdateBFG( void ) {
	idVec3 targetPos;

	if ( FindTarget( targetPos ) == NULL ) {
		return;
	}

	if ( aa_targetFrictionEnable.GetBool() ) {
		UpdateFriction( targetPos );
	}

	// by default we don't allow adhesion when we are standing still
	if ( aa_targetAdhesionEnable.GetBool() &&
		player->GetPhysics()->GetLinearVelocity().LengthSqr() > Square( aa_targetAdhesionPlayerSpeedThreshold.GetFloat() ) ) {
		UpdateAdhesion( targetPos );
	}
}

/*
================
idAimAssist::FindTarget
================
*/
idActor *idAimAssist::FindTarget( idVec3 &targetPos ) const {
	idActor *	bestTarget = NULL;
	float		bestScore = -idMath::INFINITY;

	targetPos.Zero();

	for ( idEntity *ent = gameLocal.activeEntities.Next(); ent != NULL; ent = ent->activeNode.Next() ) {
		if ( !ent->IsType( idAI::Type ) || ent->IsHidden() ) {
			continue;
		}

		idAI *ai = static_cast<idAI *>( ent );
		if ( ai->health <= 0 || ai->team == player->team || ai->ReactionTo( player ) == ATTACK_IGNORE ) {
			continue;
		}

		idVec3 primaryPos, secondaryPos;
		ComputeTargetPos( ai, primaryPos, secondaryPos );

		const idVec3 dirToTarget = primaryPos - viewPos;
		if ( dirToTarget.LengthSqr() > Square( aa_targetMaxDistance.GetFloat() ) || dirToTarget * viewAxis[0] < 0.0f ) {
			continue;
		}

		// to be consistent we always use the primary position to compute the score
		const float score = ComputeScore( primaryPos );
		if ( score <= bestScore ) {
			continue;
		}

		if ( IsVisible( ai, primaryPos ) ) {
			targetPos = primaryPos;
		} else if ( IsVisible( ai, secondaryPos ) ) {
			targetPos = secondaryPos;
		} else {
			continue;
		}

		bestTarget = ai;
		bestScore = score;
	}

	return bestTarget;
}

/*
================
idAimAssist::ComputeScore
================
*/
float idAimAssist::ComputeScore( const idVec3 &targetPos ) const {
	const float aimWeight = 0.8f;

	idVec3 dirToTarget = targetPos - viewPos;
	const float distanceToTarget = dirToTarget.Normalize();

	// the more we look at the target the higher our score
	float score = idMath::ClampFloat( 0.0f, 1.0f, viewAxis[0] * dirToTarget ) * aimWeight;

	// a target that's closer to the player gets a higher score, but that matters less
	if ( distanceToTarget < aa_targetMaxDistance.GetFloat() ) {
		score += ( 1.0f - distanceToTarget / aa_targetMaxDistance.GetFloat() ) * ( 1.0f - aimWeight );
	}

	return score;
}

/*
================
idAimAssist::IsVisible
================
*/
bool idAimAssist::IsVisible( const idActor *actor, const idVec3 &targetPos ) const {
	trace_t tr;

	gameLocal.clip.TracePoint( tr, viewPos, targetPos, MASK_MONSTERSOLID, player );
	return ( tr.fraction < 1.0f && tr.c.entityNum == actor->entityNumber );
}

/*
================
idAimAssist::ComputeTargetPos
================
*/
void idAimAssist::ComputeTargetPos( const idActor *actor, idVec3 &primaryPos, idVec3 &secondaryPos ) const {
	const idEntity *head = actor->GetHeadEntity();

	if ( head != NULL ) {
		primaryPos = head->GetPhysics()->GetOrigin();
	} else {
		primaryPos = actor->GetPhysics()->GetOrigin() + actor->EyeOffset() * 0.9f;
	}
	secondaryPos = actor->GetEyePosition();
}

/*
================
idAimAssist::DistanceFromAim

Distance between the target and the line the player looks along.
================
*/
float idAimAssist::DistanceFromAim( const idVec3 &targetPos ) const {
	const idVec3 toTarget = targetPos - viewPos;
	const float aimLength = Max( 0.0f, toTarget * viewAxis[0] );

	// can be slightly below zero when aiming exactly at the target
	return idMath::Sqrt( Max( 0.0f, toTarget.LengthSqr() - Square( aimLength ) ) );
}

/*
================
idAimAssist::UpdateAdhesion
================
*/
void idAimAssist::UpdateAdhesion( const idVec3 &targetPos ) {
	const float radius = aa_targetAdhesionRadius.GetFloat();
	if ( radius <= 0.0f ) {
		return;
	}

	// BFG doesn't normalize the difference, which pulls the wrong way if the target is across the 180 degree yaw
	idAngles aimAngles = ( targetPos - viewPos ).ToAngles() - viewAxis.ToAngles();
	aimAngles.Normalize180();

	const float yawMax = aa_targetAdhesionYawSpeedMax.GetFloat();
	const float pitchMax = aa_targetAdhesionPitchSpeedMax.GetFloat();
	const float contribution = idMath::ClampFloat( 0.0f, aa_targetAdhesionContributionPctMax.GetFloat(), 1.0f - DistanceFromAim( targetPos ) / radius );

	angleCorrection.yaw = idMath::ClampFloat( -yawMax, yawMax, aimAngles.yaw ) * contribution;
	angleCorrection.pitch = idMath::ClampFloat( -pitchMax, pitchMax, aimAngles.pitch ) * contribution;
}

/*
================
idAimAssist::ComputeFrictionRadius
================
*/
float idAimAssist::ComputeFrictionRadius( float distanceToTarget ) const {
	const float maxDistance = aa_targetFrictionMaxDistance.GetFloat();
	const float optimalDistance = aa_targetFrictionOptimalDistance.GetFloat();
	const float radius = aa_targetFrictionRadius.GetFloat();
	float fraction = 0.0f;

	if ( distanceToTarget > maxDistance ) {
		return radius;
	}

	if ( distanceToTarget <= optimalDistance ) {
		fraction = ( optimalDistance > 0.0f ) ? distanceToTarget / optimalDistance : 0.0f;
	} else if ( maxDistance > optimalDistance ) {
		fraction = 1.0f - ( distanceToTarget - optimalDistance ) / ( maxDistance - optimalDistance );
	}

	return radius + ( aa_targetFrictionOptimalRadius.GetFloat() - radius ) * fraction;
}

/*
================
idAimAssist::UpdateFriction
================
*/
void idAimAssist::UpdateFriction( const idVec3 &targetPos ) {
	const float radius = ComputeFrictionRadius( ( targetPos - viewPos ).Length() );
	const float distance = DistanceFromAim( targetPos );

	if ( distance < radius ) {
		const float scaleMin = aa_targetFrictionMultiplierMin.GetFloat();
		const float scaleMax = aa_targetFrictionMultiplierMax.GetFloat();
		frictionScalar = scaleMin + ( scaleMax - scaleMin ) * ( 1.0f - distance / radius );
	}
}

/*
================
idAimAssist::Update
================
*/
void idAimAssist::Update( void ) {
	if ( player == NULL || gameLocal.isMultiplayer || aa_mode.GetInteger() != AIMASSIST_XBOX ) {
		XboxClearTarget();
		numXboxViews = 0;
		return;
	}

	XboxFindTarget();

	const renderView_t *renderView = player->GetRenderView();
	if ( renderView == NULL ) {
		numXboxViews = 0;
		return;
	}
	for ( int i = NUM_XBOX_VIEWS - 1; i > 0; i-- ) {
		xboxViewPos[i] = xboxViewPos[i - 1];
		xboxViewAxis[i] = xboxViewAxis[i - 1];
		xboxViewFov[i] = xboxViewFov[i - 1];
	}
	// the shaking from damage is added when the view is drawn
	xboxViewPos[0] = renderView->vieworg;
	xboxViewAxis[0] = renderView->viewaxis * player->playerView.ShakeAxis();
	xboxViewFov[0] = renderView->fov_y;
	numXboxViews = Min( numXboxViews + 1, (int)NUM_XBOX_VIEWS );
}

/*
================
idAimAssist::UpdateXbox
================
*/
void idAimAssist::UpdateXbox( const usercmd_t &cmd, const idAngles &look ) {
	const bool wasLocked = xboxLocked;

	xboxLocked = false;
	xboxStrafing = false;

	if ( aa_xboxSlowdown.GetBool() ) {
		frictionScalar = xboxScale;
	}

	if ( !aa_xboxHardLock.GetBool() || !xboxInLockRadius || !XboxCanLock( cmd ) ) {
		return;
	}
	xboxLocked = true;

	// the original does this 30 times per second, with twice the angle
	xboxStrafing = ( wasLocked && cmd.rightmove != 0 && lookSpeed.AtRest() );
	const float step = ( xboxStrafing ? aa_xboxLockSpeedStrafing.GetFloat() : aa_xboxLockSpeed.GetFloat() ) / USERCMD_HZ;

	const float inputYaw = look.yaw * frictionScalar;
	const float toTargetYaw = idMath::AngleNormalize180( xboxTargetYaw - player->viewAngles.yaw );

	angleCorrection.yaw = XboxAim_LockYaw( inputYaw, toTargetYaw, step, xboxSideYaw ) - inputYaw;
	if ( xboxOldTarget ) {
		// the original adds the same angle again in every step, so half of it here
		angleCorrection.pitch = XboxAim_LockPitch( 0.0f, xboxToTargetPitch, step * 2.0f, xboxSidePitch ) * 0.5f;
	} else {
		angleCorrection.pitch = XboxAim_LockPitch( 0.0f, xboxToTargetPitch, step, xboxSidePitch );
	}
}

/*
================
idAimAssist::XboxClearTarget
================
*/
void idAimAssist::XboxClearTarget( void ) {
	xboxScale = 1.0f;
	xboxInLockRadius = false;
	xboxTargetYaw = 0.0f;
	xboxToTargetPitch = 0.0f;
	xboxSideYaw = 0;
	xboxSidePitch = 0;
	xboxOldTarget = false;
}

/*
================
idAimAssist::XboxFindTarget

The player has to look directly at the enemy, but the assist then works with a point on its body.
Weapon kick and view bobbing don't matter for the first part, but they do for the distance on the screen.
================
*/
void idAimAssist::XboxFindTarget( void ) {
	const idVec3 start = player->GetEyePosition();
	const idVec3 end = start + player->viewAngles.ToForward() * aa_xboxDistance.GetFloat();

	idEntity *ent = XboxTrace( start, end );
	if ( ent == NULL || numXboxViews < NUM_XBOX_VIEWS ) {
		// the original stops here, so the slowdown and the lock go on with the last target
		xboxOldTarget = true;
		return;
	}

	XboxClearTarget();

	if ( !ent->IsType( idAI::Type ) ) {
		return;
	}
	idAI *ai = static_cast<idAI *>( ent );
	if ( ai->health <= 0 || ai->team == player->team ) {
		return;
	}

	idVec3 targetPos;
	XboxAimPoint( ai, targetPos );

	const int view = NUM_XBOX_VIEWS - 1;
	const idVec3 dir = targetPos - xboxViewPos[view];
	float x, y;
	if ( !XboxAim_ScreenOffset( dir * xboxViewAxis[view][0], dir * xboxViewAxis[view][1], dir * xboxViewAxis[view][2],
			xboxViewFov[view], x, y ) ) {
		return;
	}
	const float distance = idMath::Sqrt( x * x + y * y );

	xboxScale = XboxAim_LookScale( distance, aa_xboxSlowdownRadius.GetFloat(), aa_xboxSlowdownMin.GetFloat() );
	xboxInLockRadius = ( distance <= aa_xboxLockRadius.GetFloat() );

	const idAngles angles = ( targetPos - start ).ToAngles();
	xboxTargetYaw = angles.yaw;
	xboxToTargetPitch = idMath::AngleNormalize180( angles.pitch - player->viewAngles.pitch );

	// a positive yaw is to the left, a positive pitch is down
	xboxSideYaw = ( x > 0.0f ) - ( x < 0.0f );
	xboxSidePitch = ( y < 0.0f ) - ( y > 0.0f );
}

/*
================
idAimAssist::XboxTrace

Returns what the player is looking at, or NULL if there's nothing.

The PC version tests shots against the visible shape of a monster. The Xbox version only has the box that
monsters also use for moving. So parts outside of it, like the top of a head, don't count as the monster.
================
*/
idEntity *idAimAssist::XboxTrace( const idVec3 &start, const idVec3 &end ) const {
	const int mask = MASK_SHOT_RENDERMODEL | CONTENTS_BODY | CONTENTS_CORPSE;
	trace_t tr, shape;

	gameLocal.clip.TracePoint( tr, start, end, mask & ~CONTENTS_RENDERMODEL, player );

	// visible shapes do count for everything else
	gameLocal.clip.TracePoint( shape, start, end, mask, player );
	if ( shape.fraction < tr.fraction ) {
		const idEntity *owner = gameLocal.entities[ shape.c.entityNum ];
		if ( owner != NULL && owner->IsType( idAFAttachment::Type ) ) {
			owner = static_cast<const idAFAttachment *>( owner )->GetBody();
		}
		if ( owner == NULL || !owner->IsType( idActor::Type ) ) {
			tr = shape;
		}
	}

	idEntity *ent = tr.fraction < 1.0f ? gameLocal.entities[ tr.c.entityNum ] : NULL;

	// The cyberdemon is the only big_monster. It has no box for moving, so the original uses one around its visible shape.
	float nearest = tr.fraction;
	for ( idEntity *check = gameLocal.activeEntities.Next(); check != NULL; check = check->activeNode.Next() ) {
		if ( !check->IsType( idAI::Type ) || check->IsHidden() || !check->spawnArgs.GetBool( "big_monster" ) ) {
			continue;
		}
		const renderEntity_t *shapeEntity = check->GetRenderEntity();
		const idMat3 toLocal = shapeEntity->axis.Transpose();
		float fraction = 0.0f;
		if ( shapeEntity->bounds.RayIntersection( ( start - shapeEntity->origin ) * toLocal, ( end - start ) * toLocal, fraction )
				&& fraction >= 0.0f && fraction < nearest ) {
			nearest = fraction;
			ent = check;
		}
	}
	return ent;
}

/*
================
idAimAssist::XboxAimPoint
================
*/
void idAimAssist::XboxAimPoint( idAI *ai, idVec3 &targetPos ) const {
	// the Xbox version has an "aim_joint" in the definitions of these monsters
	static const char *aimJoints[][2] = {
		{ "monster_demon_archvile", "Waist" },
		{ "monster_zombie_commando_cgun", "spine_1" }
	};
	static const char *defaultJoints[] = { "Chest", "Hips", "Body", "Head" };

	const char *classname = ai->spawnArgs.GetString( "classname" );
	const char *aimJoint = ai->spawnArgs.GetString( "aim_joint" );
	for ( int i = 0; aimJoint[0] == '\0' && i < (int)( sizeof( aimJoints ) / sizeof( aimJoints[0] ) ); i++ ) {
		// also matches the variants, their names only have something added to the end
		if ( idStr::Icmpn( classname, aimJoints[i][0], strlen( aimJoints[i][0] ) ) == 0 ) {
			aimJoint = aimJoints[i][1];
		}
	}

	jointHandle_t joint = INVALID_JOINT;
	if ( aimJoint[0] != '\0' ) {
		joint = ai->GetAnimator()->GetJointHandle( aimJoint );
	}
	for ( int i = 0; joint == INVALID_JOINT && i < (int)( sizeof( defaultJoints ) / sizeof( defaultJoints[0] ) ); i++ ) {
		joint = ai->GetAnimator()->GetJointHandle( defaultJoints[i] );
	}

	idMat3 axis;
	if ( joint == INVALID_JOINT || !ai->GetJointWorldTransform( joint, gameLocal.time, targetPos, axis ) ) {
		targetPos = ai->GetPhysics()->GetOrigin();
	}
}

/*
================
idAimAssist::XboxCanLock
================
*/
bool idAimAssist::XboxCanLock( const usercmd_t &cmd ) const {
	const idWeapon *weapon = player->weapon.GetEntity();

	// the lock ends while sprinting, but dhewm3's option to always run sets the same button all the time
	const bool alwaysRun = cvarSystem->GetCVarBool( "in_alwaysRun" ) && cvarSystem->GetCVarBool( "in_allowAlwaysRunInSP" );
	const bool sprinting = ( cmd.buttons & BUTTON_RUN ) && !alwaysRun;

	if ( !( cmd.buttons & BUTTON_ATTACK ) || sprinting || weapon == NULL || weapon->AmmoInClip() == 0 ) {
		return false;
	}

	// only the resulting angles are known here, so calculate how much the stick can turn the view at the limit
	const float lookValue = StickLookValue( aa_xboxLockStickLimit.GetFloat(), cvarSystem->GetCVarFloat( "joy_deadZone" ),
		cvarSystem->GetCVarBool( "joy_gammaLook" ), cvarSystem->GetCVarFloat( "joy_powerScale" ) );

	return lookSpeed.Yaw() < lookValue * cvarSystem->GetCVarFloat( "joy_yawSpeed" ) &&
		lookSpeed.Pitch() < lookValue * cvarSystem->GetCVarFloat( "joy_pitchSpeed" );
}
