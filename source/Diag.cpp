#include "Diag.h"

#include <cstdlib>
#include <ctime>
#include <fstream>
#include <mutex>

#if defined( _WIN32 )
	#include <windows.h>
#else
	#include <sys/stat.h>
#endif

namespace schlieren::diag
{
namespace
{
constexpr const char* kAppName = "schlieren";

std::mutex g_mutex;
std::string g_path;
bool g_ready = false;

std::string environmentVariable( const char* name )
{
	const char* value = std::getenv( name );
	return value ? std::string( value ) : std::string();
}

std::string homeDirectory()
{
#if defined( _WIN32 )
	std::string local = environmentVariable( "LOCALAPPDATA" );
	if( !local.empty() )
		return local;
	return environmentVariable( "USERPROFILE" );
#else
	return environmentVariable( "HOME" );
#endif
}

/// Same locations the rest of the fleet uses, so one folder holds everything.
std::string logDirectory()
{
	const std::string override_ = environmentVariable( "SCHLIEREN_LOG_DIR" );
	if( !override_.empty() )
		return override_;

	const std::string home = homeDirectory();
#if defined( _WIN32 )
	return home + "\\" + kAppName + "\\logs";
#elif defined( __APPLE__ )
	return home + "/Library/Logs/" + kAppName;
#else
	const std::string state = environmentVariable( "XDG_STATE_HOME" );
	return ( state.empty() ? home + "/.local/state" : state ) + "/" + kAppName + "/logs";
#endif
}

/// Make the log folder and its parents, one component at a time, WITHOUT a
/// shell.
///
/// This was `std::system( "mkdir -p '<folder>'" )`: a fork and a shell inside
/// the host's process, milliseconds, and broken outright by a quote anywhere in
/// the path (a home folder called O'Brien) -- the folder was never made and
/// the log, the one record of which shader failed to compile, was silently
/// never written. mkdir(2) is a syscall and takes the path as it is. It runs
/// from InitGL (diag::init), never from a constructor: Arena 7.29 scans and
/// constructs plugins on one thread while it deinitialises another on a
/// second, and a constructor must take microseconds and touch no disk.
void createDirectories( const std::string& path )
{
#if defined( _WIN32 )
	std::string partial;
	for( char c : path )
	{
		partial += c;
		if( c == '\\' || c == '/' )
			CreateDirectoryA( partial.c_str(), nullptr );
	}
	CreateDirectoryA( path.c_str(), nullptr );
#else
	std::string partial;
	for( size_t i = 0; i < path.size(); ++i )
	{
		partial += path[ i ];
		if( path[ i ] == '/' && partial.size() > 1 )
			(void)::mkdir( partial.c_str(), 0755 );
	}
	(void)::mkdir( path.c_str(), 0755 );
#endif
}

std::string timestamp( const char* format )
{
	const std::time_t now = std::time( nullptr );
	std::tm local {};
#if defined( _WIN32 )
	localtime_s( &local, &now );
#else
	localtime_r( &now, &local );
#endif
	char buffer[ 64 ] {};
	std::strftime( buffer, sizeof( buffer ), format, &local );
	return buffer;
}

void write( const char* level, const std::string& message )
{
	std::lock_guard<std::mutex> lock( g_mutex );
	if( !g_ready )
		return;

	// Opened and closed per line rather than held open. An effect logs a
	// handful of lines per session, and a plugin holding a file handle open
	// for the life of the host is a worse trade than the open() cost. It also
	// means nothing is buffered when the host exits.
	std::ofstream file( g_path, std::ios::app );
	if( !file )
		return;
	file << timestamp( "%Y-%m-%dT%H:%M:%S" ) << " " << level << " " << kAppName << ": " << message
		 << std::endl;
}
} // namespace

void init()
{
	{
		std::lock_guard<std::mutex> lock( g_mutex );
		if( g_ready )
			return;

		const std::string directory = logDirectory();
		createDirectories( directory );
#if defined( _WIN32 )
		g_path = directory + "\\" + kAppName + "." + timestamp( "%Y-%m-%d" ) + ".log";
#else
		g_path = directory + "/" + kAppName + "." + timestamp( "%Y-%m-%d" ) + ".log";
#endif
		g_ready = true;
	}

	info( std::string( "plugin loaded build=" ) + __DATE__ + " " + __TIME__ );
}

void info( const std::string& message )
{
	write( "INFO ", message );
}

void warn( const std::string& message )
{
	write( "WARN ", message );
}

void error( const std::string& message )
{
	write( "ERROR", message );
}

std::string logPath()
{
	std::lock_guard<std::mutex> lock( g_mutex );
	return g_path;
}

} // namespace schlieren::diag
