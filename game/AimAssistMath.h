/*
===========================================================================

Controller aim assist for dhewm3

This file is free software: you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free
Software Foundation, either version 3 of the License, or (at your option)
any later version.

===========================================================================
*/

#ifndef __GAME_AIMASSISTMATH_H__
#define __GAME_AIMASSISTMATH_H__

#include <math.h>

/*
===============================================================================

	The formulas of the aim assist in the original Xbox version of Doom 3.

	They are kept free of engine code, so test/aimassist_math_test.cpp can
	compare them with the results of the original.

===============================================================================
*/

/*
================
XboxAim_ScreenOffset

Calculates how far a point is to the left of and above the crosshair, in pixels of a 640x480 screen.
forward, left and up tell where it is as seen from the view, fovY is the vertical field of view in degrees.
Wide screens only add to the sides, so this goes by the height. Returns false if the point isn't in front.

The original's screen goes from 0 to 639 and from 0 to 479, but the crosshair counts as being at 320, 240.
So everything is about half a pixel further to the left and down.
================
*/
static inline bool XboxAim_ScreenOffset( float forward, float left, float up, float fovY, float &x, float &y ) {
	x = y = 0.0f;
	if ( forward <= 0.0f || fovY <= 0.0f ) {
		return false;
	}
	const float size = 1.0f / ( forward * tanf( fovY * ( 3.14159265f / 360.0f ) ) );
	x = 320.0f - 319.5f * ( 1.0f - left * size * 0.75f );
	y = 239.5f * ( 1.0f + up * size ) - 240.0f;
	return true;
}

/*
================
XboxAim_LookScale

Returns the factor for the look input if the enemy is distance pixels away from the crosshair.
================
*/
static inline float XboxAim_LookScale( float distance, float radius, float minScale ) {
	if ( radius <= 0.0f || distance >= radius ) {
		return 1.0f;
	}
	if ( distance == 0.0f ) {
		// looks like an oversight in the original, but it does this
		return 0.0f;
	}
	return minScale + ( 1.0f - minScale ) * ( distance / radius );
}

/*
================
XboxAim_LockYaw

Returns the change of the yaw, given the change caused by the look input and the angle to the target
before that. The view moves by step and stays on the target once it's within reach.

side is 1 or -1, and tells which way to turn if it isn't. The original gets it from the screen, not from
the angle. The screen moves with weapon kick and is one step old, so it can be the wrong way.
================
*/
static inline float XboxAim_LockYaw( float input, float toTarget, float step, int side ) {
	if ( toTarget == 0.0f ) {
		return input;
	}
	if ( fabsf( toTarget - input ) <= step ) {
		return toTarget;
	}
	return input + step * side;
}

/*
================
XboxAim_LockPitch

Same for the pitch. Unlike the yaw, the original always lets the look input through.
================
*/
static inline float XboxAim_LockPitch( float input, float toTarget, float step, int side ) {
	if ( fabsf( toTarget ) <= step ) {
		return input + toTarget;
	}
	return input + step * side;
}

/*
================
StickLookValue

The curve dhewm3 applies to the stick before it's multiplied with joy_yawSpeed and joy_pitchSpeed.
stick is the deflection from 0 to 1, including the dead zone.
================
*/
static inline float StickLookValue( float stick, float deadZone, bool gammaLook, float powerScale ) {
	if ( stick <= deadZone || deadZone >= 1.0f ) {
		return 0.0f;
	}
	const float value = ( stick - deadZone ) / ( 1.0f - deadZone );
	return gammaLook ? powf( 1.04712854805f, value * 100.0f ) * 0.01f : powf( value, powerScale );
}

/*
===============================================================================

	LookSpeed

	Tells how fast the look stick turns the view.

	dhewm3 multiplies the stick with the real time since the previous tick. If
	the frame rate is below 60, it runs several ticks right after each other in
	one frame. The first one gets nearly all of the movement and the others next
	to nothing, so the movement of a single tick says little about the stick.
	That's why ticks without enough time are added to the next one, and the
	last known speed counts until then.

===============================================================================
*/
class LookSpeed {
public:
	enum {
		MIN_MSEC = 8,		// half a tick
		MAX_MSEC = 100		// the engine doesn't count more than this for one tick either
	};

					LookSpeed( void ) { Clear(); }

	void			Clear( void ) {
						yaw = pitch = sumYaw = sumPitch = 0.0f;
						sumMsec = 0;
						known = false;
					}

					// adds the change of the angles in one tick, and the real time it took
	void			Add( float yawChange, float pitchChange, int msec ) {
						sumYaw += yawChange;
						sumPitch += pitchChange;
						sumMsec += msec < MAX_MSEC ? msec : MAX_MSEC;
						if ( sumMsec < MIN_MSEC ) {
							return;
						}
						yaw = fabsf( sumYaw ) * 1000.0f / sumMsec;
						pitch = fabsf( sumPitch ) * 1000.0f / sumMsec;
						sumYaw = sumPitch = 0.0f;
						sumMsec = 0;
						known = true;
					}

					// in degrees per second, never negative
	float			Yaw( void ) const { return yaw; }
	float			Pitch( void ) const { return pitch; }

	bool			AtRest( void ) const { return known && yaw == 0.0f && pitch == 0.0f; }

private:
	float			yaw;
	float			pitch;
	float			sumYaw;
	float			sumPitch;
	int				sumMsec;
	bool			known;
};

#endif /* !__GAME_AIMASSISTMATH_H__ */
