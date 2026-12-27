/*
===========================================================================

Controller aim assist for dhewm3

This file is free software: you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free
Software Foundation, either version 3 of the License, or (at your option)
any later version.

===========================================================================
*/

/*
	Compares AimAssistMath.h with results of the original Xbox game.

	xbox_reference.csv was made by running the aim assist functions of the
	original executable in an emulator, with made-up inputs:

	slow	distance from the crosshair in pixels, resulting yaw scale, resulting pitch scale
	lock	look input x, look input y, strafe input, locked in the previous step, within the lock radius,
			locked, yaw and pitch before, yaw and pitch after, scale of the look input, yaw and pitch of the target

	usage: aimassist_math_test xbox_reference.csv
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../game/AimAssistMath.h"

// settings of the original
static const float ADJUST_RADIUS	= 100.0f;
static const float ADJUST_MIN		= 0.3f;
static const float LOCK_SPEED		= 1.0f;		// degrees per step
static const float LOCK_SPEED_FAST	= 4.0f;
static const int   LOCK_THRESHOLD	= 20;		// look input units
static const float DEG_PER_UNIT		= 0.022f * 5.0f;	// m_yaw * sensitivity, as set for the reference run

static const float MAX_ANGLE_ERROR	= 0.0001f;
static const float MAX_SCALE_ERROR	= 0.00001f;

static float Normalize180( float angle ) {
	angle = fmodf( angle, 360.0f );
	if ( angle > 180.0f ) {
		angle -= 360.0f;
	} else if ( angle <= -180.0f ) {
		angle += 360.0f;
	}
	return angle;
}

int main( int argc, char **argv ) {
	char	line[512];
	int		numSlow = 0, numLock = 0, numActive = 0, numFast = 0, numBad = 0;
	float	worstScale = 0.0f, worstAngle = 0.0f;

	FILE *f = argc > 1 ? fopen( argv[1], "r" ) : NULL;
	if ( f == NULL ) {
		printf( "usage: aimassist_math_test xbox_reference.csv\n" );
		return 1;
	}

	while ( fgets( line, sizeof( line ), f ) ) {
		float distance, scaleX, scaleY;
		int mx, my, strafe, wasLocked, inRadius, locked;
		float yaw, pitch, newYaw, newPitch, scale, targetYaw, targetPitch;

		if ( sscanf( line, "slow,%f,%f,%f", &distance, &scaleX, &scaleY ) == 3 ) {
			numSlow++;
			// the original freezes the look input when aiming exactly at the target, that's left out on purpose
			const float expected = distance == 0.0f ? ADJUST_MIN : scaleX;
			const float error = fabsf( XboxAim_LookScale( distance, ADJUST_RADIUS, ADJUST_MIN ) - expected );
			worstScale = error > worstScale ? error : worstScale;
			if ( error > MAX_SCALE_ERROR || scaleX != scaleY ) {
				printf( "mismatch: %s", line );
				numBad++;
			}
		} else if ( sscanf( line, "lock,%d,%d,%d,%d,%d,%d,%f,%f,%f,%f,%f,%f,%f", &mx, &my, &strafe, &wasLocked, &inRadius, &locked,
				&yaw, &pitch, &newYaw, &newPitch, &scale, &targetYaw, &targetPitch ) == 13 ) {
			numLock++;
			float yawChange = -DEG_PER_UNIT * scale * mx;
			float pitchChange = DEG_PER_UNIT * scale * my;

			const bool active = inRadius && abs( mx ) < LOCK_THRESHOLD && abs( my ) < LOCK_THRESHOLD;
			if ( active ) {
				const bool fast = wasLocked && mx == 0 && my == 0 && strafe != 0;
				const float step = fast ? LOCK_SPEED_FAST : LOCK_SPEED;
				yawChange = XboxAim_LockYaw( yawChange, Normalize180( targetYaw - yaw ), step );
				pitchChange = XboxAim_LockPitch( pitchChange, targetPitch - pitch, step );
				numActive++;
				numFast += fast;
			}

			const float yawError = fabsf( Normalize180( yaw + yawChange - newYaw ) );
			const float pitchError = fabsf( pitch + pitchChange - newPitch );
			const float error = yawError > pitchError ? yawError : pitchError;
			worstAngle = error > worstAngle ? error : worstAngle;
			if ( error > MAX_ANGLE_ERROR || active != ( locked != 0 ) ) {
				printf( "mismatch, off by %f degrees: %s", error, line );
				numBad++;
			}
		}
	}
	fclose( f );

	printf( "slowdown: %d cases, worst difference %f\n", numSlow, worstScale );
	printf( "lock: %d cases (%d locked, %d of them fast), worst difference %f degrees\n", numLock, numActive, numFast, worstAngle );
	printf( "%d mismatches\n", numBad );

	return ( numBad == 0 && numSlow > 0 && numActive > 0 && numFast > 0 ) ? 0 : 1;
}
