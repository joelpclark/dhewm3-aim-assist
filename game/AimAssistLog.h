/*
===========================================================================

Controller aim assist for dhewm3

This file is free software: you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free
Software Foundation, either version 3 of the License, or (at your option)
any later version.

===========================================================================
*/

#ifndef __GAME_AIMASSISTLOG_H__
#define __GAME_AIMASSISTLOG_H__

/*
===============================================================================

	Writes what the aim assist did to logs/aimassist_<date>_<time>.log in the
	mod's folder in fs_savepath, one file per session. That's how problems can
	be looked at afterwards, because dhewm3 has no log file of its own on Linux.

	The file is created when the first level starts. While playing, it gets
	about one line per minute.

===============================================================================
*/

// what happened in one tick
typedef struct {
	int					mode;			// aimAssistMode_t
	int					msec;			// real time since the previous tick
	bool				mouse;			// the mouse was the last device used to look around
	float				lookSpeed;		// of the look input, in degrees per second
	bool				slowed;
	bool				turned;			// the view was pulled or locked
	bool				locked;
	bool				lockedStrafing;	// locked, with the higher speed for strafing
} aimAssistTick_t;

class idAimAssistLog {
public:
						idAimAssistLog( void );

						// call when a level starts or a savegame gets loaded
	void				StartLevel( const char *mapName, const char *settings );
	void				AddTick( const aimAssistTick_t &tick );
						// call before the game library is unloaded
	void				Close( void );

private:
	idFile *			file;
	bool				failed;			// the file couldn't be created, so don't try again
	char				lastSettings[1024];

	// since the last summary
	int					mode;
	int					numFrames;		// estimated
	int					msec;
	int					longestMsec;
	int					mouseMsec;
	float				topLookSpeed;
	int					slowedMsec;
	int					turnedMsec;
	int					strafingMsec;
	int					numLocks;
	bool				wasLocked;

	bool				Open( void );
	void				Write( const char *text );
	void				WriteSummary( void );
	void				ClearSummary( void );
};

#endif /* !__GAME_AIMASSISTLOG_H__ */
