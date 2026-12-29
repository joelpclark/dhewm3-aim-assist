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
#include "Actor.h"
#include "Player.h"
#include "Game_local.h"

#include "AimAssist.h"

static idCVar aa_mode( "aa_mode", "1", CVAR_GAME | CVAR_INTEGER, "controller aim assist: 0 = off, 1 = Doom 3 BFG Edition", 0, AIMASSIST_NUM_MODES - 1, idCmdSystem::ArgCompletion_Integer<0,AIMASSIST_NUM_MODES-1> );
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
	usingMouse = false;
	viewPos.Zero();
	viewAxis.Identity();
	frictionScalar = 1.0f;
	angleCorrection.Zero();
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
	if ( !UpdateInput( cmd, look ) || !IsAllowed() ) {
		return;
	}

	player->GetViewPos( viewPos, viewAxis );

	switch( aa_mode.GetInteger() ) {
		case AIMASSIST_BFG:
			UpdateBFG();
			break;
	}

	// the engine already added the look input to the angles in the usercmd, so take back the part that's too much
	deltaViewAngles.yaw += look.yaw * ( frictionScalar - 1.0f ) + angleCorrection.yaw;
	deltaViewAngles.pitch += look.pitch * ( frictionScalar - 1.0f ) + angleCorrection.pitch;

	if ( aa_debug.GetBool() ) {
		gameLocal.Printf( "aa: frame %d look %.4f %.4f scale %.4f correction %.4f %.4f\n", gameLocal.framenum,
			look.yaw, look.pitch, frictionScalar, angleCorrection.yaw, angleCorrection.pitch );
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
