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
	Compares AimAssistMath.h with results of the original Xbox game, and checks
	how the speed of the look stick is measured.

	xbox_reference.csv was made by running the aim assist functions of the
	original executable in an emulator, with made-up inputs:

	slow	distance from the crosshair in pixels, resulting yaw scale, resulting pitch scale
	target	what the crosshair is on, position of the target as seen from the view (forward, left, up),
			look scale and "within the lock radius" before, and both after
	lock	look input x, look input y, strafe input, locked in the previous step, within the lock radius,
			locked, yaw and pitch before, yaw and pitch after, scale of the look input, yaw and pitch of the target,
			side of the target on the screen for yaw and pitch, pitch of the view when the target was found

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

static const float LOCK_RADIUS		= 50.0f;
static const float FOV_Y			= 73.739795f;	// 90 degrees wide at 4:3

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

// The engine turns the view by speed * time, with the time in whole milliseconds. Checks what LookSpeed makes of a stick
// that's held still and then let go, with this real time per tick.
static bool TestLookSpeed( const char *name, const int *msec, int numMsec ) {
	static const float SPEED = 38.0f;
	LookSpeed	lookSpeed;
	int			numBad = 0;

	for ( int i = 0; i < 60; i++ ) {
		const int time = msec[i % numMsec];
		lookSpeed.Add( SPEED * 0.001f * time, SPEED * -0.0005f * time, time );
		if ( fabsf( lookSpeed.Yaw() - SPEED ) > 0.01f || fabsf( lookSpeed.Pitch() - SPEED * 0.5f ) > 0.01f || lookSpeed.AtRest() ) {
			numBad++;
		}
	}
	for ( int i = 0; i < 60; i++ ) {
		lookSpeed.Add( 0.0f, 0.0f, msec[i % numMsec] );
		// the rest of the last frame can still have some movement
		if ( i >= numMsec && !lookSpeed.AtRest() ) {
			numBad++;
		}
	}

	printf( "stick speed, %s: %d wrong\n", name, numBad );
	return numBad == 0;
}

int main( int argc, char **argv ) {
	char	line[512];
	int		numSlow = 0, numTarget = 0, numLock = 0, numActive = 0, numFast = 0, numBad = 0;
	float	worstScale = 0.0f, worstAngle = 0.0f;

	FILE *f = argc > 1 ? fopen( argv[1], "r" ) : NULL;
	if ( f == NULL ) {
		printf( "usage: aimassist_math_test xbox_reference.csv\n" );
		return 1;
	}

	while ( fgets( line, sizeof( line ), f ) ) {
		float distance, scaleX, scaleY;
		int mx, my, strafe, wasLocked, inRadius, locked;
		int sideYaw, sidePitch, radiusBefore, radiusAfter;
		float yaw, pitch, newYaw, newPitch, scale, targetYaw, targetPitch, oldPitch;
		float forward, left, up, scaleBefore, scaleAfter;
		char kind[32];

		if ( sscanf( line, "slow,%f,%f,%f", &distance, &scaleX, &scaleY ) == 3 ) {
			numSlow++;
			const float error = fabsf( XboxAim_LookScale( distance, ADJUST_RADIUS, ADJUST_MIN ) - scaleX );
			worstScale = error > worstScale ? error : worstScale;
			if ( error > MAX_SCALE_ERROR || scaleX != scaleY ) {
				printf( "mismatch: %s", line );
				numBad++;
			}
		} else if ( sscanf( line, "target,%31[^,],%f,%f,%f,%f,%d,%f,%d", kind, &forward, &left, &up, &scaleBefore, &radiusBefore,
				&scaleAfter, &radiusAfter ) == 8 ) {
			numTarget++;
			// same rules as in idAimAssist::XboxFindTarget: only a living enemy counts, and "nothing" keeps the last result
			float x, y, expected = 1.0f;
			int expectedRadius = 0;
			if ( !strcmp( kind, "nothing" ) ) {
				expected = scaleBefore;
				expectedRadius = radiusBefore;
			} else if ( !strcmp( kind, "enemy" ) && XboxAim_ScreenOffset( forward, left, up, FOV_Y, x, y ) ) {
				const float r = sqrtf( x * x + y * y );
				expected = XboxAim_LookScale( r, ADJUST_RADIUS, ADJUST_MIN );
				expectedRadius = ( r <= LOCK_RADIUS );
			}
			const float error = fabsf( expected - scaleAfter );
			worstScale = error > worstScale ? error : worstScale;
			if ( error > MAX_SCALE_ERROR || expectedRadius != radiusAfter ) {
				printf( "mismatch: %s", line );
				numBad++;
			}
		} else if ( sscanf( line, "lock,%d,%d,%d,%d,%d,%d,%f,%f,%f,%f,%f,%f,%f,%d,%d,%f", &mx, &my, &strafe, &wasLocked, &inRadius, &locked,
				&yaw, &pitch, &newYaw, &newPitch, &scale, &targetYaw, &targetPitch, &sideYaw, &sidePitch, &oldPitch ) == 16 ) {
			numLock++;
			float yawChange = -DEG_PER_UNIT * scale * mx;
			float pitchChange = DEG_PER_UNIT * scale * my;

			const bool active = inRadius && abs( mx ) < LOCK_THRESHOLD && abs( my ) < LOCK_THRESHOLD;
			if ( active ) {
				const bool fast = wasLocked && mx == 0 && my == 0 && strafe != 0;
				const float step = fast ? LOCK_SPEED_FAST : LOCK_SPEED;
				yawChange = XboxAim_LockYaw( yawChange, Normalize180( targetYaw - yaw ), step, sideYaw );
				pitchChange = XboxAim_LockPitch( pitchChange, targetPitch - oldPitch, step, sidePitch );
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

	printf( "slowdown: %d cases, target: %d cases, worst difference %f\n", numSlow, numTarget, worstScale );
	printf( "lock: %d cases (%d locked, %d of them fast), worst difference %f degrees\n", numLock, numActive, numFast, worstAngle );
	printf( "%d mismatches\n", numBad );

	static const int fps60[] = { 17, 17, 16 };
	static const int fps30[] = { 33, 0, 33, 1 };
	static const int fps20[] = { 48, 1, 1 };
	static const int slowTicks[] = { 24, 9 };	// 30 fps, and the game code itself needs 9 ms
	if ( !TestLookSpeed( "60 fps", fps60, 3 ) || !TestLookSpeed( "30 fps", fps30, 4 ) || !TestLookSpeed( "20 fps", fps20, 3 ) ||
		!TestLookSpeed( "slow ticks", slowTicks, 2 ) ) {
		numBad++;
	}

	return ( numBad == 0 && numSlow > 0 && numTarget > 0 && numActive > 0 && numFast > 0 ) ? 0 : 1;
}
