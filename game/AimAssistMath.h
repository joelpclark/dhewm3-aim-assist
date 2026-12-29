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
XboxAim_LookScale

Returns the factor for the look input if the enemy is distance pixels away from the crosshair.
================
*/
static inline float XboxAim_LookScale( float distance, float radius, float minScale ) {
	if ( radius <= 0.0f || distance >= radius ) {
		return 1.0f;
	}
	return minScale + ( 1.0f - minScale ) * ( distance / radius );
}

/*
================
XboxAim_LockYaw

Returns the change of the yaw, given the change caused by the look input and the angle to the target
before that. The view moves by step towards the target and stays on it once it's within reach.
================
*/
static inline float XboxAim_LockYaw( float input, float toTarget, float step ) {
	if ( toTarget == 0.0f ) {
		return input;
	}
	if ( fabsf( toTarget - input ) <= step ) {
		return toTarget;
	}
	return input + ( toTarget > 0.0f ? step : -step );
}

/*
================
XboxAim_LockPitch

Same for the pitch. Unlike the yaw, the original always lets the look input through.
================
*/
static inline float XboxAim_LockPitch( float input, float toTarget, float step ) {
	if ( fabsf( toTarget ) <= step ) {
		return input + toTarget;
	}
	return input + ( toTarget > 0.0f ? step : -step );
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

#endif /* !__GAME_AIMASSISTMATH_H__ */
