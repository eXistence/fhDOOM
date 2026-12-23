/*
===========================================================================

Doom 3 GPL Source Code
Copyright (C) 1999-2011 id Software LLC, a ZeniMax Media company.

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

/*
MapBench: parses the map files of the game data with idMapFile::Parse and reports
how long it takes and how many string allocations it causes, without starting the game.

	MapBench [-parser] [-runs N] [-basepath dir] [filter ...]

Maps come from the regular file system (pk4 files and loose files below fs_basepath).
Only maps whose path contains one of the filters are parsed, all maps without filters.
With -parser it tokenizes scripts and guis with idParser instead.
*/

#include "../idlib/precompiled.h"
#include "../sys/sys_local.h"
#pragma hdrstop

#include <algorithm>
#include <chrono>
#include <vector>

idSession *			session = NULL;
idDeclManager *		declManager = NULL;
idEventLoop *		eventLoop = NULL;

int idEventLoop::JournalLevel( void ) const { return 0; }

/*
==============================================================

	idCommon

==============================================================
*/

#define STDIO_PRINT( pre, post )	\
	va_list argptr;					\
	va_start( argptr, fmt );		\
	printf( pre );					\
	vprintf( fmt, argptr );			\
	printf( post );					\
	va_end( argptr )


class idCommonLocal : public idCommon {
public:
							idCommonLocal( void ) {}

	virtual void			Init( int argc, const char **argv, const char *cmdline ) {}
	virtual void			Shutdown( void ) {}
	virtual void			Quit( void ) {}
	virtual bool			IsInitialized( void ) const { return true; }
	virtual void			Frame( void ) {}
	virtual void			GUIFrame( bool execCmd, bool network  ) {}
	virtual void			Async( void ) {}
	virtual void			StartupVariable( const char *match, bool once ) {}
	virtual void			InitTool( const toolFlag_t tool, const idDict *dict ) {}
	virtual void			ActivateTool( bool active ) {}
	virtual void			WriteConfigToFile( const char *filename ) {}
	virtual void			WriteFlaggedCVarsToFile( const char *filename, int flags, const char *setCmd ) {}
	virtual void			BeginRedirect( char *buffer, int buffersize, void (*flush)( const char * ) ) {}
	virtual void			EndRedirect( void ) {}
	virtual void			SetRefreshOnPrint( bool set ) {}
	virtual void			Printf( const char *fmt, ... ) { va_list argptr; va_start( argptr, fmt ); VPrintf( fmt, argptr ); va_end( argptr ); }
	virtual void			VPrintf( const char *fmt, va_list arg );
	virtual void			DPrintf( const char *fmt, ... ) {}
	virtual void			Warning( const char *fmt, ... ) { STDIO_PRINT( "WARNING: ", "\n" ); }
	virtual void			DWarning( const char *fmt, ...) {}
	virtual void			PrintWarnings( void ) {}
	virtual void			ClearWarnings( const char *reason ) {}
	virtual void			Error( const char *fmt, ... ) { STDIO_PRINT( "ERROR: ", "\n" ); exit( 1 ); }
	virtual void			FatalError( const char *fmt, ... ) { STDIO_PRINT( "FATAL ERROR: ", "\n" ); exit( 1 ); }
	virtual const idLangDict *GetLanguageDict() { return NULL; }
	virtual const char *	KeysFromBinding( const char *bind ) { return NULL; }
	virtual const char *	BindingFromKey( const char *key ) { return NULL; }
	virtual int				ButtonState( int key ) { return 0; }
	virtual int				KeyState( int key ) { return 0; }

	// Printf writes into the buffer instead of stdout until EndCapture. The buffer is a plain
	// char array, so capturing does not allocate strings itself.
	void					BeginCapture( char *buffer, int size ) { captureBuffer = buffer; captureSize = size; captureLength = 0; buffer[0] = '\0'; }
	void					EndCapture( void ) { captureBuffer = NULL; }

private:
	char *					captureBuffer = NULL;
	int						captureSize = 0;
	int						captureLength = 0;
};

void idCommonLocal::VPrintf( const char *fmt, va_list arg ) {
	if ( !captureBuffer ) {
		vprintf( fmt, arg );
		return;
	}
	if ( captureLength < captureSize - 1 ) {
		const int written = idStr::vsnPrintf( captureBuffer + captureLength, captureSize - captureLength, fmt, arg );
		captureLength = ( written < 0 ) ? captureSize - 1 : Min( captureLength + written, captureSize - 1 );
	}
}

idCVar com_developer( "developer", "0", CVAR_BOOL|CVAR_SYSTEM, "developer mode" );

idCommonLocal		commonLocal;
idCommon *			common = &commonLocal;

/*
==============================================================

	idSys

==============================================================
*/

void			Sys_Mkdir( const char *path ) {}
ID_TIME_T			Sys_FileTimeStamp( FILE *fp ) { return 0; }

#ifdef _WIN32

#include <io.h>
#include <direct.h>

const char *Sys_Cwd( void ) {
	static char cwd[1024];

	_getcwd( cwd, sizeof( cwd ) - 1 );
	cwd[sizeof( cwd ) - 1] = 0;

	return cwd;
}

const char *Sys_DefaultCDPath( void ) {
	return "";
}

// the first directory above the executable that has a base folder with pk4 files,
// so the benchmark finds the game data from the build output directory
const char *Sys_DefaultBasePath( void ) {
	// not an idStr: a static string would be freed after idLib::ShutDown
	static char basePath[ MAX_PATH ];

	char exePath[ MAX_PATH ];
	if ( GetModuleFileNameA( NULL, exePath, sizeof( exePath ) ) > 0 ) {
		idStr dir = exePath;
		dir.BackSlashesToSlashes();
		dir.StripFilename();
		while ( !dir.IsEmpty() ) {
			if ( _access( va( "%s/" BASE_GAMEDIR "/pak000.pk4", dir.c_str() ), 0 ) == 0 ) {
				idStr::Copynz( basePath, dir, sizeof( basePath ) );
				return basePath;
			}
			dir.StripFilename();
		}
	}
	return Sys_Cwd();
}

const char *Sys_DefaultSavePath( void ) {
	return cvarSystem->GetCVarString( "fs_basepath" );
}

const char *Sys_EXEPath( void ) {
	return "";
}

int Sys_ListFiles( const char *directory, const char *extension, idStrList &list ) {
	idStr		search;
	struct _finddata_t findinfo;
	intptr_t	findhandle;
	int			flag;

	if ( !extension) {
		extension = "";
	}

	// passing a slash as extension will find directories
	if ( extension[0] == '/' && extension[1] == 0 ) {
		extension = "";
		flag = 0;
	} else {
		flag = _A_SUBDIR;
	}

	sprintf( search, "%s\\*%s", directory, extension );

	// search
	list.Clear();

	findhandle = _findfirst( search, &findinfo );
	if ( findhandle == -1 ) {
		return -1;
	}

	do {
		if ( flag ^ ( findinfo.attrib & _A_SUBDIR ) ) {
			list.Append( findinfo.name );
		}
	} while ( _findnext( findhandle, &findinfo ) != -1 );

	_findclose( findhandle );

	return list.Num();
}

#else

#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

const char *Sys_Cwd( void ) {
	static char cwd[1024];
	return getcwd( cwd, sizeof( cwd ) ) ? cwd : "";
}

const char *	Sys_DefaultCDPath( void ) { return ""; }
const char *	Sys_DefaultBasePath( void ) { return Sys_Cwd(); }
const char *	Sys_DefaultSavePath( void ) { return cvarSystem->GetCVarString( "fs_basepath" ); }
const char *	Sys_EXEPath( void ) { return ""; }

int Sys_ListFiles( const char *directory, const char *extension, idStrList &list ) {
	list.Clear();

	DIR *dir = opendir( directory );
	if ( !dir ) {
		return -1;
	}

	// a slash as extension lists directories
	const bool dirsOnly = extension && !idStr::Cmp( extension, "/" );
	const idStr suffix = ( extension && !dirsOnly ) ? extension : "";
	while ( const dirent *entry = readdir( dir ) ) {
		struct stat st;
		if ( stat( va( "%s/%s", directory, entry->d_name ), &st ) == -1 || ( S_ISDIR( st.st_mode ) != 0 ) != dirsOnly ) {
			continue;
		}
		const idStr name = entry->d_name;
		if ( name.Right( suffix.Length() ).Icmp( suffix ) == 0 ) {
			list.Append( name );
		}
	}
	closedir( dir );

	return list.Num();
}

#endif

xthreadInfo *	g_threads[MAX_THREADS];
int				g_thread_count;

void			Sys_CreateThread( xthread_t function, void *parms, xthreadPriority priority, xthreadInfo &info, const char *name, xthreadInfo *threads[MAX_THREADS], int *thread_count ) {}
void			Sys_DestroyThread( xthreadInfo& info ) {}

void			Sys_EnterCriticalSection( int index ) {}
void			Sys_LeaveCriticalSection( int index ) {}

void			Sys_WaitForEvent( int index ) {}
void			Sys_TriggerEvent( int index ) {}

/*
==============
idSysLocal stub
==============
*/
void			idSysLocal::DebugPrintf( const char *fmt, ... ) {}
void			idSysLocal::DebugVPrintf( const char *fmt, va_list arg ) {}

double			idSysLocal::GetClockTicks( void ) { return 0.0; }
double			idSysLocal::ClockTicksPerSecond( void ) { return 1.0; }
cpuid_t			idSysLocal::GetProcessorId( void ) { return (cpuid_t)0; }
const char *	idSysLocal::GetProcessorString( void ) { return ""; }
const char *	idSysLocal::FPU_GetState( void ) { return ""; }
bool			idSysLocal::FPU_StackIsEmpty( void ) { return true; }
void			idSysLocal::FPU_SetFTZ( bool enable ) {}
void			idSysLocal::FPU_SetDAZ( bool enable ) {}

bool			idSysLocal::LockMemory( void *ptr, int bytes ) { return false; }
bool			idSysLocal::UnlockMemory( void *ptr, int bytes ) { return false; }

void			idSysLocal::GetCallStack( address_t *callStack, const int callStackSize ) { memset( callStack, 0, callStackSize * sizeof( callStack[0] ) ); }
const char *	idSysLocal::GetCallStackStr( const address_t *callStack, const int callStackSize ) { return ""; }
const char *	idSysLocal::GetCallStackCurStr( int depth ) { return ""; }
void			idSysLocal::ShutdownSymbols( void ) {}

intptr_t		idSysLocal::DLL_Load( const char *dllName ) { return 0; }
void *			idSysLocal::DLL_GetProcAddress( intptr_t dllHandle, const char *procName ) { return NULL; }
void			idSysLocal::DLL_Unload( intptr_t dllHandle ) { }
void			idSysLocal::DLL_GetFileName( const char *baseName, char *dllName, int maxLength ) { }

sysEvent_t		idSysLocal::GenerateMouseButtonEvent( int button, bool down ) { sysEvent_t ev; memset( &ev, 0, sizeof( ev ) ); return ev; }
sysEvent_t		idSysLocal::GenerateMouseMoveEvent( int deltax, int deltay ) { sysEvent_t ev; memset( &ev, 0, sizeof( ev ) ); return ev; }

void			idSysLocal::OpenURL( const char *url, bool quit ) { }
void			idSysLocal::StartProcess( const char *exeName, bool quit ) { }

void			idSysLocal::FPU_EnableExceptions( int exceptions ) { }

idSysLocal		sysLocal;
idSys *			sys = &sysLocal;


/*
==============================================================

	benchmark

==============================================================
*/

// same flags as idMapFile::Parse
const int MAP_LEXER_FLAGS = LEXFL_NOSTRINGCONCAT | LEXFL_NOSTRINGESCAPECHARS | LEXFL_ALLOWPATHNAMES;

typedef std::chrono::steady_clock benchClock_t;

static double MsSince( benchClock_t::time_point start ) {
	return std::chrono::duration<double, std::milli>( benchClock_t::now() - start ).count();
}

// minimum and median of the timed runs
struct timing_t {
	std::vector<double>	ms;

	void	Add( double t ) { ms.push_back( t ); }
	double	Min( void ) const { return *std::min_element( ms.begin(), ms.end() ); }
	double	Median( void ) const {
		std::vector<double> sorted( ms );
		std::sort( sorted.begin(), sorted.end() );
		const size_t mid = sorted.size() / 2;
		return ( sorted.size() & 1 ) ? sorted[ mid ] : ( sorted[ mid - 1 ] + sorted[ mid ] ) * 0.5;
	}
};

// cumulative counters of the string data allocator
struct stringStats_t {
	int		allocs = 0;
	int		frees = 0;
	int		resizes = 0;
};

// reads the counters from the output of the showStringMemory command
static stringStats_t GetStringStats( void ) {
	char output[ 1024 ];
	commonLocal.BeginCapture( output, sizeof( output ) );
	idStr::ShowMemoryUsage_f( idCmdArgs() );
	commonLocal.EndCapture();

	stringStats_t stats;
	for ( const char *line = output; line; line = strchr( line, '\n' ) ) {
		if ( *line == '\n' ) {
			line++;
		}
		if ( sscanf( line, "%d string allocations, %d string frees, %d string resizes", &stats.allocs, &stats.frees, &stats.resizes ) == 3 ) {
			break;
		}
	}
	return stats;
}

struct mapResult_t {
	int				kiloBytes = 0;
	int				entities = 0;
	int				primitives = 0;
	unsigned int	crc = 0;
	double			readMs = 0.0;
	double			lexMs = 0.0;
	double			parseMs = 0.0;
	double			parseMedianMs = 0.0;
	int				lexAllocs = 0;
	int				parseAllocs = 0;
};

static const char *const RESULT_HEADER = "%-30s %7s %6s %7s %10s %8s %8s %8s %8s %9s %9s\n";
static const char *const RESULT_FORMAT = "%-30s %7d %6d %7d 0x%08x %8.1f %8.1f %8.1f %8.1f %9d %9d\n";

static void PrintResult( const char *name, const mapResult_t &r ) {
	printf( RESULT_FORMAT, name, r.kiloBytes, r.entities, r.primitives, r.crc, r.readMs, r.lexMs, r.parseMs, r.parseMedianMs, r.lexAllocs, r.parseAllocs );
}

// runs every phase once untimed, then 'runs' times timed
static bool BenchmarkMap( const char *mapName, int runs, mapResult_t &result ) {
	// read: loading the file is part of idMapFile::Parse, this shows how much of it
	void *buffer = NULL;
	const int length = fileSystem->ReadFile( mapName, &buffer );
	if ( length <= 0 ) {
		printf( "%s: could not read the file\n", mapName );
		return false;
	}
	result.kiloBytes = length >> 10;

	timing_t readTime;
	for ( int run = 0; run < runs; run++ ) {
		const benchClock_t::time_point start = benchClock_t::now();
		void *data = NULL;
		fileSystem->ReadFile( mapName, &data );
		readTime.Add( MsSince( start ) );
		fileSystem->FreeFile( data );
	}

	// lex: only tokenize the file, with the lexer settings of the map parser
	timing_t lexTime;
	stringStats_t lexStart;
	for ( int run = 0; run <= runs; run++ ) {
		if ( run == 1 ) {
			lexStart = GetStringStats();
		}
		const benchClock_t::time_point start = benchClock_t::now();
		{
			idLexer src( MAP_LEXER_FLAGS );
			src.LoadMemory( static_cast<const char *>( buffer ), length, mapName );
			idToken token;
			while ( src.ReadToken( &token ) ) {
			}
		}
		if ( run > 0 ) {
			lexTime.Add( MsSince( start ) );
		}
	}
	const stringStats_t lexEnd = GetStringStats();
	fileSystem->FreeFile( buffer );

	// parse: the real thing, deleting the map is not timed
	timing_t parseTime;
	stringStats_t parseStart;
	for ( int run = 0; run <= runs; run++ ) {
		if ( run == 1 ) {
			parseStart = GetStringStats();
		}
		idMapFile *map = new idMapFile;
		const benchClock_t::time_point start = benchClock_t::now();
		const bool parsed = map->Parse( mapName, true );
		const double ms = MsSince( start );
		if ( !parsed ) {
			printf( "%s: idMapFile::Parse failed\n", mapName );
			delete map;
			return false;
		}
		if ( run == 0 ) {
			result.entities = map->GetNumEntities();
			for ( int i = 0; i < map->GetNumEntities(); i++ ) {
				result.primitives += map->GetEntity( i )->GetNumPrimitives();
			}
			result.crc = map->GetGeometryCRC();
		} else {
			parseTime.Add( ms );
		}
		delete map;
	}
	const stringStats_t parseEnd = GetStringStats();

	result.readMs = readTime.Min();
	result.lexMs = lexTime.Min();
	result.parseMs = parseTime.Min();
	result.parseMedianMs = parseTime.Median();
	result.lexAllocs = ( lexEnd.allocs - lexStart.allocs ) / runs;
	result.parseAllocs = ( parseEnd.allocs - parseStart.allocs ) / runs;
	return true;
}

// tokenizes a script or gui with idParser. 'unread' puts every token back once and reads it again
static int ReadAllTokens( const char *text, int length, const char *fileName, bool unread ) {
	idParser src( LEXFL_NOERRORS | LEXFL_NOWARNINGS | LEXFL_ALLOWMULTICHARLITERALS );
	src.LoadMemory( text, length, fileName );
	idToken token;
	int numTokens = 0;
	// a missing include file fails one read only, so do not stop at the first failure
	int numFailures = 0;
	while ( numFailures < 100 ) {
		if ( !src.ReadToken( &token ) ) {
			numFailures++;
			continue;
		}
		numTokens++;
		if ( unread ) {
			src.UnreadToken( &token );
			src.ReadToken( &token );
		}
	}
	return numTokens;
}

static void BenchmarkParser( const idStrList &files, int runs ) {
	printf( "\n%d scripts and guis read with idParser, times in ms (minimum of the runs)\n\n", files.Num() );
	printf( "%-40s %7s %8s %8s %8s\n", "file", "KB", "tokens", "read", "unread" );

	int totalBytes = 0;
	int totalTokens = 0;
	double totalReadMs = 0.0;
	double totalUnreadMs = 0.0;
	for ( int i = 0; i < files.Num(); i++ ) {
		void *buffer = NULL;
		const int length = fileSystem->ReadFile( files[i], &buffer );
		if ( length <= 0 ) {
			continue;
		}
		const char *text = static_cast<const char *>( buffer );
		int numTokens = 0;
		timing_t readTime, unreadTime;
		for ( int run = 0; run <= runs; run++ ) {
			const benchClock_t::time_point readStart = benchClock_t::now();
			numTokens = ReadAllTokens( text, length, files[i], false );
			const double readMs = MsSince( readStart );
			const benchClock_t::time_point unreadStart = benchClock_t::now();
			ReadAllTokens( text, length, files[i], true );
			const double unreadMs = MsSince( unreadStart );
			if ( run > 0 ) {
				readTime.Add( readMs );
				unreadTime.Add( unreadMs );
			}
		}
		fileSystem->FreeFile( buffer );
		printf( "%-40s %7d %8d %8.3f %8.3f\n", files[i].c_str(), length >> 10, numTokens, readTime.Min(), unreadTime.Min() );

		totalBytes += length;
		totalTokens += numTokens;
		totalReadMs += readTime.Min();
		totalUnreadMs += unreadTime.Min();
	}
	printf( "%-40s %7d %8d %8.3f %8.3f\n", "total", totalBytes >> 10, totalTokens, totalReadMs, totalUnreadMs );
}

static bool MatchesFilter( const char *mapName, const idStrList &filters ) {
	if ( filters.IsEmpty() ) {
		return true;
	}
	for ( int i = 0; i < filters.Num(); i++ ) {
		if ( idStr::FindText( mapName, filters[i], false ) >= 0 ) {
			return true;
		}
	}
	return false;
}

static void AppendMatchingFiles( const char *folder, const char *extension, const idStrList &filters, idStrList &out ) {
	idFileList *files = fileSystem->ListFilesTree( folder, extension, true );
	for ( int i = 0; i < files->GetNumFiles(); i++ ) {
		if ( MatchesFilter( files->GetFile( i ), filters ) ) {
			out.Append( files->GetFile( i ) );
		}
	}
	fileSystem->FreeFileList( files );
}

static void PrintUsage( void ) {
	printf( "usage: MapBench [-parser] [-runs N] [-basepath dir] [filter ...]\n"
			"  parses every map whose path contains one of the filters (all maps without filters)\n"
			"  -parser        tokenize scripts and guis with idParser instead of parsing maps\n"
			"  -runs N        timed runs per map after one untimed run (default 3)\n"
			"  -basepath dir  game directory that contains " BASE_GAMEDIR "/ (default: searched upwards from the executable)\n" );
}

// all strings of the benchmark live in here, so they are freed before idLib::ShutDown
static int RunBenchmark( int argc, char** argv ) {
	int runs = 3;
	bool parser = false;
	idStrList filters;
	for ( int i = 1; i < argc; i++ ) {
		if ( idStr::Icmp( argv[i], "-runs" ) == 0 && i + 1 < argc ) {
			runs = Max( atoi( argv[++i] ), 1 );
		} else if ( idStr::Icmp( argv[i], "-basepath" ) == 0 && i + 1 < argc ) {
			cvarSystem->SetCVarString( "fs_basepath", argv[++i] );
		} else if ( idStr::Icmp( argv[i], "-parser" ) == 0 ) {
			parser = true;
		} else if ( argv[i][0] == '-' ) {
			PrintUsage();
			return 1;
		} else {
			filters.Append( argv[i] );
		}
	}

	fileSystem->Init();

	if ( parser ) {
		idStrList files;
		AppendMatchingFiles( "script", ".script", filters, files );
		AppendMatchingFiles( "guis", ".gui", filters, files );
		BenchmarkParser( files, runs );
		fileSystem->Shutdown( false );
		return files.Num() ? 0 : 1;
	}

	idStrList maps;
	AppendMatchingFiles( "maps", ".map", filters, maps );

	if ( maps.IsEmpty() ) {
		printf( "no maps found\n" );
		PrintUsage();
	} else {
#ifdef _DEBUG
		const char *config = "debug";
#else
		const char *config = "optimized";
#endif
		printf( "\n%d maps, %d timed runs each, %s build, sizeof( idStr ) = %d\n", maps.Num(), runs, config, (int)sizeof( idStr ) );
		printf( "times in ms (minimum of the runs, parse~ is the median), allocs are string allocations per run\n\n" );
		printf( RESULT_HEADER, "map", "KB", "ents", "prims", "crc", "read", "lex", "parse", "parse~", "lexAllocs", "allocs" );

		mapResult_t total;
		int parsed = 0;
		for ( int i = 0; i < maps.Num(); i++ ) {
			mapResult_t result;
			if ( !BenchmarkMap( maps[i], runs, result ) ) {
				continue;
			}
			PrintResult( maps[i], result );
			parsed++;

			total.kiloBytes += result.kiloBytes;
			total.entities += result.entities;
			total.primitives += result.primitives;
			total.crc ^= result.crc;		// a combined fingerprint to compare builds
			total.readMs += result.readMs;
			total.lexMs += result.lexMs;
			total.parseMs += result.parseMs;
			total.parseMedianMs += result.parseMedianMs;
			total.lexAllocs += result.lexAllocs;
			total.parseAllocs += result.parseAllocs;
		}

		if ( parsed > 1 ) {
			PrintResult( va( "total (%d maps)", parsed ), total );
		}
		if ( total.parseMs > 0.0 ) {
			printf( "\nparse throughput %.1f MB/s\n", ( total.kiloBytes / 1024.0 ) / ( total.parseMs / 1000.0 ) );
		}
	}

	fileSystem->Shutdown( false );

	return maps.Num() ? 0 : 1;
}

/*
==============================================================

	main

==============================================================
*/

int main( int argc, char** argv ) {
	// show each result as soon as it is done, also when the output is piped
	setvbuf( stdout, NULL, _IONBF, 0 );

	idLib::common = common;
	idLib::cvarSystem = cvarSystem;
	idLib::fileSystem = fileSystem;
	idLib::sys = sys;

	idLib::Init();
	cmdSystem->Init();
	cvarSystem->Init();
	idCVar::RegisterStaticVars();

	const int result = RunBenchmark( argc, argv );

	cvarSystem->Shutdown();
	cmdSystem->Shutdown();
	idLib::ShutDown();

	return result;
}
