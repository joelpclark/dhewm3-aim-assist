/*
===========================================================================

Controller aim assist for dhewm3

This file is free software: you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free
Software Foundation, either version 3 of the License, or (at your option)
any later version.

===========================================================================
*/

#include <time.h>

#include "sys/platform.h"
#include "framework/FileSystem.h"

#include "gamesys/SysCvar.h"
#include "Player.h"
#include "Game_local.h"

#include "AimAssist.h"
#include "AimAssistLog.h"

#ifndef AA_VERSION
#define AA_VERSION "dev"
#endif

static idCVar aa_log( "aa_log", "1", CVAR_GAME | CVAR_BOOL, "write a log file of each session to the logs folder of the mod" );

static const int SUMMARY_MSEC		= 60 * 1000;
static const int MIN_SUMMARY_MSEC	= 1000;		// shorter ones say nothing

// if the frame rate is too low, dhewm3 runs several ticks right after each other in one frame
static const int MIN_FRAME_MSEC		= 8;
// longer ones are pauses, mostly for loading
static const int MAX_FRAME_MSEC		= 100;

/*
================
FormatTime
================
*/
static void FormatTime( char *text, int size, const char *format ) {
	const time_t now = time( NULL );
	const struct tm *local = localtime( &now );

	if ( local == NULL || strftime( text, size, format, local ) == 0 ) {
		text[0] = '\0';
	}
}

/*
================
idAimAssistLog::idAimAssistLog
================
*/
idAimAssistLog::idAimAssistLog( void ) {
	file = NULL;
	failed = false;
	lastSettings[0] = '\0';
	mode = AIMASSIST_OFF;
	ClearSummary();
}

/*
================
idAimAssistLog::Open
================
*/
bool idAimAssistLog::Open( void ) {
	char date[64];

	if ( file != NULL ) {
		return true;
	}
	if ( failed ) {
		return false;
	}

	FormatTime( date, sizeof( date ), "%Y-%m-%d_%H%M%S" );
	const idStr name = va( "logs/aimassist_%s.log", date );

	// append, so nothing is lost if the file exists
	file = fileSystem->OpenFileAppend( name.c_str(), false, "fs_savepath" );
	if ( file == NULL ) {
		gameLocal.Warning( "Aim assist: couldn't create %s", name.c_str() );
		failed = true;
		return false;
	}

	FormatTime( date, sizeof( date ), "%Y-%m-%d %H:%M:%S" );
	file->Printf( "Controller Aim Assist %s, %s\n", AA_VERSION, date );
	file->Printf( "%s\n", cvarSystem->GetCVarString( "si_version" ) );
	return true;
}

/*
================
idAimAssistLog::Write
================
*/
void idAimAssistLog::Write( const char *text ) {
	char clock[16];

	if ( !Open() ) {
		return;
	}
	FormatTime( clock, sizeof( clock ), "%H:%M:%S" );
	file->Printf( "%s %s\n", clock, text );
	// so it's there after a crash
	file->Flush();
}

/*
================
idAimAssistLog::StartLevel
================
*/
void idAimAssistLog::StartLevel( const char *mapName, const char *settings ) {
	WriteSummary();

	if ( !aa_log.GetBool() ) {
		return;
	}

	Write( va( "level %s", mapName ) );
	if ( idStr::Cmp( settings, lastSettings ) != 0 ) {
		Write( va( "settings: %s", settings ) );
		idStr::Copynz( lastSettings, settings, sizeof( lastSettings ) );
	}
}

/*
================
idAimAssistLog::AddTick
================
*/
void idAimAssistLog::AddTick( const aimAssistTick_t &tick ) {
	if ( !aa_log.GetBool() ) {
		return;
	}

	// a summary is always about one mode
	if ( tick.mode != mode || msec >= SUMMARY_MSEC ) {
		WriteSummary();
		mode = tick.mode;
	}

	const int time = Min( tick.msec, MAX_FRAME_MSEC );
	numFrames += ( time >= MIN_FRAME_MSEC );
	msec += time;
	longestMsec = Max( longestMsec, tick.msec );
	if ( tick.mouse ) {
		mouseMsec += time;
	} else {
		topLookSpeed = Max( topLookSpeed, tick.lookSpeed );
	}
	if ( tick.slowed ) {
		slowedMsec += time;
	}
	if ( tick.turned ) {
		turnedMsec += time;
	}
	if ( tick.lockedStrafing ) {
		strafingMsec += time;
	}
	numLocks += ( tick.locked && !wasLocked );
	wasLocked = tick.locked;
}

/*
================
idAimAssistLog::WriteSummary
================
*/
void idAimAssistLog::WriteSummary( void ) {
	static const char *names[AIMASSIST_NUM_MODES] = { "off", "BFG Edition", "Xbox" };

	if ( msec >= MIN_SUMMARY_MSEC && aa_log.GetBool() ) {
		idStr text = va( "%s: %d s, about %d fps, longest frame %d ms, mouse %d%%, top stick speed %d deg/s",
			names[mode], msec / 1000, idMath::Ftoi( numFrames * 1000.0f / msec + 0.5f ), longestMsec,
			idMath::Ftoi( mouseMsec * 100.0f / msec ), idMath::Ftoi( topLookSpeed + 0.5f ) );
		if ( mode != AIMASSIST_OFF ) {
			text += va( ", slowed %.1f s", slowedMsec * 0.001f );
		}
		if ( mode == AIMASSIST_BFG ) {
			text += va( ", pulled %.1f s", turnedMsec * 0.001f );
		} else if ( mode == AIMASSIST_XBOX ) {
			text += va( ", locked %.1f s in %d locks, %.1f s of it at strafing speed", turnedMsec * 0.001f, numLocks, strafingMsec * 0.001f );
		}
		Write( text.c_str() );
	}
	ClearSummary();
}

/*
================
idAimAssistLog::ClearSummary
================
*/
void idAimAssistLog::ClearSummary( void ) {
	numFrames = 0;
	msec = 0;
	longestMsec = 0;
	mouseMsec = 0;
	topLookSpeed = 0.0f;
	slowedMsec = 0;
	turnedMsec = 0;
	strafingMsec = 0;
	numLocks = 0;
	wasLocked = false;
}

/*
================
idAimAssistLog::Close
================
*/
void idAimAssistLog::Close( void ) {
	WriteSummary();
	if ( file != NULL ) {
		Write( "end" );
		fileSystem->CloseFile( file );
		file = NULL;
	}
	failed = false;
	lastSettings[0] = '\0';
}
