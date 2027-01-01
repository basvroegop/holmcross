// package.c -- started by a player, outside this checkout: the files beside the program, the log, and message boxes
//
// The program counts as packaged when lib/ beside it holds the package's own SDL2. Then it can be started without any
// option (Steam takes only a program, no script): it looks for the disc image itself, starts on the full screen,
// writes the log to a file, and says in a box why it stopped.
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#ifdef _WIN32
#include "windows/host.h"
#define SayInBox        Windows_Say
#elif defined( __wasm__ )
#include "../wasm/inside/host.h"
#define SayInBox        Host_Say
#define ProgramFile     Host_ProgramFile
#else
#include <signal.h>
#include <sys/wait.h>
#endif
#include "port.h"
#include "anydisc.h"
#include "mods.h"
#include "portwords.h"

#ifndef ProgramFile
#define ProgramFile( to, size )     readlink( "/proc/self/exe", to, size )          // the length of its path, or not more than 0
#endif

#define OTHER_MAX       300

static int      boxes;                  // a stop is said in a box
static char     logPath[PATH_MAX];

/* ===== Places ===== */

int Package_Path( const char *name, char *path )
{
    ssize_t length = ProgramFile( path, PATH_MAX - 1 );
    char    *slash;

    if ( length <= 0 ) {
        return 0;
    }
    path[length] = 0;
    slash = strrchr( path, '/' );
    if ( !slash || slash + 1 - path + strlen( name ) >= PATH_MAX ) {
        return 0;
    }
    strcpy( slash + 1, name );
    return access( path, F_OK ) == 0;
}

int Package_IsPackaged( void )
{
    char path[PATH_MAX];

    return Port_OnAndroid() || Package_Path( OWN_SDL, path );           // there the program is a library in an app, and nothing lies beside it
}

const char *Package_LauncherFolder( void )
{
    const char *folder = getenv( LAUNCHER_DATA );

    return folder && *folder ? folder : NULL;
}

#ifndef _WIN32                                  // that one is in windows/start.c
void Package_DataPath( const char *name, char *path )
{
    const char  *data = getenv( "XDG_DATA_HOME" ), *home = getenv( "HOME" ), *chosen = getenv( "WILDARMS_DATA" );
    int         length;

    if ( Package_LauncherFolder() && !Port_OnWindows() ) {
        length = snprintf( path, PATH_MAX, "%s/%s", Package_LauncherFolder(), name );
    } else if ( Port_OnWindows() ) {                   // the outside asks Windows for the folder and puts it there (wasm/outside/windows/start.c)
        if ( !chosen || !*chosen ) {
            Port_Stop( PORT_WORD( "Windows does not say where the folder \"Saved Games\" is." ) );
        }
        length = snprintf( path, PATH_MAX, "%s/%s", chosen, name );
    } else if ( Port_OnMac() ) {
        length = snprintf( path, PATH_MAX, "%s/" MAC_DATA "%s", home ? home : ".", name );
    } else if ( data && *data == '/' ) {
        length = snprintf( path, PATH_MAX, "%s/wildarms/%s", data, name );
    } else {
        length = snprintf( path, PATH_MAX, "%s/.local/share/wildarms/%s", home ? home : ".", name );
    }
    if ( length >= PATH_MAX ) {
        Port_Stop( PORT_WORD( "the path of %s is too long" ), name );
    }
}
#endif

void Package_MakeFolders( const char *path )
{
    char    folder[PATH_MAX];
    char    *p;

    snprintf( folder, sizeof( folder ), "%s", path );
    for ( p = folder + 1; *p; p++ ) {
        if ( *p == '/' ) {
            *p = 0;
            mkdir( folder, 0755 );
            *p = '/';
        }
    }
}

/* ===== The disc image ===== */

// The American release is known by its size, and a European one by what is in it: their sizes are not all known to us.
static int ReadImage( void *of, long long at, void *to, int size )
{
    return pread( *(int *)of, to, size, at ) == size;
}

static imageKind_t LookAt( const char *path, int *release, long long *wanted )
{
    int         file = open( path, O_RDONLY | O_CLOEXEC );
    imageKind_t kind = file < 0 ? IMAGE_NOT_RAW : AnyDisc_Look( ReadImage, &file, release, wanted );

    if ( file >= 0 ) {
        close( file );
    }
    return kind;
}

static int IsEuropean( const char *path )
{
    long long   wanted;
    int         release;

    return LookAt( path, &release, &wanted ) == IMAGE_RIGHT && release != AMERICAN_RELEASE;
}

// Looks in one folder for an image of the game, whatever its name: the American one, or with "european" one of those, of several the first in our list. In other: what
// is wrong with a file that looks like an image but is not the right one.
static int FindDiscIn( const char *folder, int european, char *path, char *other )
{
    static const char *const    kinds[] = { ".chd", ".iso", ".img", ".pbp", ".ecm", ".zip", ".7z", ".rar" };
    DIR                         *dir = opendir( folder );
    struct dirent               *entry;
    char                        now[PATH_MAX];
    int                         best = LANGUAGE_RELEASES;

    while ( dir && best >= 0 && ( entry = readdir( dir ) ) ) {
        const char  *end = strrchr( entry->d_name, '.' );
        struct stat st;
        unsigned    i;
        int         release;
        long long   wanted;

        if ( !end || snprintf( now, PATH_MAX, "%s/%s", folder, entry->d_name ) >= PATH_MAX || stat( now, &st )
             || !S_ISREG( st.st_mode ) ) {
            continue;
        }
        if ( !strcasecmp( end, ".bin" ) ) {
            if ( !european && st.st_size == AMERICAN_BYTES ) {
                strcpy( path, now );
                best = AMERICAN_RELEASE;
            } else if ( european && st.st_size != AMERICAN_BYTES ) {
                imageKind_t kind = LookAt( now, &release, &wanted );

                if ( kind == IMAGE_RIGHT && release != AMERICAN_RELEASE && release < best ) {
                    strcpy( path, now );
                    best = release;
                } else if ( kind == IMAGE_SHORT ) {
                    snprintf( other, OTHER_MAX, "\n\n" PORT_WORD( "\"%.200s\" is not complete: it has %lld of %lld bytes." ), entry->d_name, (long long)st.st_size, wanted );
                } else if ( kind != IMAGE_RIGHT || release == AMERICAN_RELEASE ) {
                    snprintf( other, OTHER_MAX, "\n\n" PORT_WORD( "\"%.200s\" has %lld bytes: another disc, or not a whole one." ), entry->d_name, (long long)st.st_size );
                }
            }
        }
        for ( i = 0; i < sizeof( kinds ) / sizeof( kinds[0] ) && !*other; i++ ) {
            if ( !strcasecmp( end, kinds[i] ) ) {
                snprintf( other, OTHER_MAX, "\n\n" PORT_WORD( "\"%.200s\" has to be unpacked or converted to BIN/CUE first." ),
                          entry->d_name );
            }
        }
    }
    if ( dir ) {
        closedir( dir );
    }
    return best < LANGUAGE_RELEASES;
}

// Where the player told Setup that the image lies and stays: the line in DISC_FILE that is no remark (port/setup/build.c writes it). 1: it says a place.
static int RememberedDisc( char *path )
{
    char    file[PATH_MAX], line[PATH_MAX];
    FILE    *from = Package_Path( Port_OnMac() ? MAC_DISC_FILE : DISC_FILE, file ) ? fopen( file, "r" ) : NULL;
    int     found = 0;

    while ( from && !found && fgets( line, sizeof( line ), from ) ) {
        line[strcspn( line, "\r\n" )] = 0;
        if ( *line && *line != '#' ) {
            strcpy( path, line );
            found = 1;
        }
    }
    if ( from ) {
        fclose( from );
    }
    return found;
}

int Package_DiscFolder( int number, char *to )
{
    if ( number > 1 || !( Port_OnAndroid() || Package_IsPackaged() ) ) {
        return 0;
    }
    if ( Port_OnAndroid() || Port_OnMac() ) {
        if ( number == 0 ) {
            Package_DataPath( "disc", to );
            return 1;
        }
        return Port_OnMac() && Package_Path( "../../..", to );
    }
    return Package_Path( number ? "disc" : ".", to ) || number == 0;
}

// First where the player has said that it is. In the folders the American disc comes first; a European one beside it is that of the setting "Language".
static const char *FindInFolders( const char *folder, const char *second, char *path, char *other )
{
    struct stat st;
    char        remembered[PATH_MAX];
    int         european, isRemembered = RememberedDisc( remembered );

    if ( isRemembered && !stat( remembered, &st ) && ( st.st_size == AMERICAN_BYTES || IsEuropean( remembered ) ) ) {
        return strcpy( path, remembered );
    }
    for ( european = 0; european < 2; european++ ) {
        if ( FindDiscIn( folder, european, path, other ) || ( second && FindDiscIn( second, european, path, other ) ) ) {
            return path;
        }
        if ( isRemembered ) {
            Port_Stop( PORT_WORD( "The disc image is not where it was when the game was set up:\n%s" ) "\n\n"
                       PORT_WORD( "If that is on a drive or a memory card, connect it and start the game again. If the image has been moved, run Holmcross Setup once more and "
                                  "choose it there, or copy the .bin file to:\n%s" ), remembered, folder );
        }
    }
    return NULL;
}

const char *Package_FindDisc( void )
{
    static char path[PATH_MAX];
    char        folder[PATH_MAX], disc[PATH_MAX], other[OTHER_MAX] = "";
    const char  *chosen = getenv( "WILDARMS_DISC" );

    if ( chosen && *chosen ) {
        return chosen;
    }
    if ( Port_OnAndroid() ) {
        // The app's own folder, which its Java has told (port/android/app/): the only one that it may look into without asking.
        snprintf( folder, sizeof( folder ), "%s/disc", getenv( "XDG_DATA_HOME" ) ? getenv( "XDG_DATA_HOME" ) : "" );
        mkdir( folder, 0755 );
        if ( FindDiscIn( folder, 0, path, other ) || FindDiscIn( folder, 1, path, other ) ) {
            return path;
        }
        Port_Stop( PORT_WORD( "No disc image found. Choose \"Disc image\" below: the game needs the .bin file of your own disc of Wild Arms, the American release (637163856 bytes) "
                              "or a European one." ) "%s", other );
    }
    if ( Package_IsPackaged() ) {
        if ( Port_OnMac() ) {
            // Beside the program, and in its own folder too: a Mac may start a program that was loaded from the network from another place than where it lies.
            Package_DataPath( "disc", folder );
            Package_MakeFolders( folder );
            mkdir( folder, 0755 );
            if ( FindInFolders( folder, Package_Path( "../../..", disc ) ? disc : NULL, path, other ) ) {
                return path;
            }
            Port_Stop( PORT_WORD( "No disc image found. Copy the .bin file of your own disc of Wild Arms, the American release (637163856 bytes) or a European one, to the "
                                  "folder in which \"Holmcross\" itself is, or to this one:\n%s" ) "%s\n\n" PORT_WORD( "(In the Finder: Go, Go to Folder.)" ), folder, other );
        }
        Package_Path( "", folder );
        folder[strlen( folder ) - 1] = 0;
        if ( FindInFolders( folder, Package_Path( "disc", disc ) ? disc : NULL, path, other ) ) {
            return path;
        }
        Port_Stop( PORT_WORD( "No disc image found. Copy the .bin file of your own disc of Wild Arms, the American release (637163856 bytes) or a European one, to:\n%s" ) "%s", folder, other );
    }
    return "disc/Wild Arms (USA).bin";
}

/* ===== The log and the boxes ===== */

static char translated[3 * PATH_MAX + 1024];        // what a box says, in the player's language; the log has it in English

// Whether that run stood still or had to be helped on (watch.c); a frame that only took long does not count.
static int TellsOfTrouble( const char *path )
{
    char    line[1024];
    FILE    *file = fopen( path, "r" );
    int     tells = 0;

    while ( file && !tells && fgets( line, sizeof( line ), file ) ) {
        tells = strstr( line, " watch: " ) && !strstr( line, "no new frame" );
    }
    if ( file ) {
        fclose( file );
    }
    return tells;
}

// The log of the run before is kept as well: who starts again after a fault still has it. And the last that tells of a standstill
// is kept for good, for a player often reports one only after some more runs.
void Package_Start( void )
{
    char previous[PATH_MAX], standstill[PATH_MAX];

    boxes = 1;
    Log_SetKinds( "sys,pad,card" );
    Log_LeaveOut( LOG_PRESS );                  // two lines for each button would leave no room for the rest: the app sends the end of the log only
    if ( isatty( STDERR_FILENO ) ) {
        return;
    }
    // a launcher looks for the newest .log in a folder of its own, and sends that along when a game has crashed
    Package_DataPath( Package_LauncherFolder() ? "logs/log.log" : "log.txt", logPath );
    Package_DataPath( Package_LauncherFolder() ? "logs/log-previous.log" : "log-previous.txt", previous );
    Package_DataPath( Package_LauncherFolder() ? "logs/log-standstill.log" : "log-standstill.txt", standstill );
    Package_MakeFolders( logPath );
    if ( TellsOfTrouble( previous ) ) {
        rename( previous, standstill );
    }
    rename( logPath, previous );
    if ( !freopen( logPath, "a", stderr ) ) {
        logPath[0] = 0;
    }
    setvbuf( stderr, NULL, _IOLBF, 0 );
    Log_Always( GAME_TITLE " " GAME_VERSION );
}

#ifdef SayInBox
static void SayMessage( char *message )
{
    SayInBox( message, 0 );
}

// Android's Java sees only that the program is gone. No words: that was meant (port/wasm/outside/android.c).
void Package_End( void )
{
    if ( boxes && Port_OnAndroid() && !Leave_IsAway() ) {
        SayInBox( "", 0 );
    }
}

void Package_Warn( const char *format, ... )
{
    char    text[PATH_MAX + 512];
    va_list args;

    va_start( args, format );
    vsnprintf( text, sizeof( text ), format, args );
    va_end( args );
    Log_Always( "%s", text );
    if ( boxes ) {
        PortWords_ForBox( text, translated, sizeof( translated ) );
        SayInBox( translated, 1 );
    }
}
#else
void Package_End( void )
{
}

static void SayMessage( char *message )
{
    char *const args[] = { "wildarms", "--message", message, NULL };
    sigset_t    none;

    sigemptyset( &none );
    sigprocmask( SIG_SETMASK, &none, NULL );
    fflush( stderr );
    execv( "/proc/self/exe", args );
}

void Package_Warn( const char *format, ... )
{
    char    text[PATH_MAX + 512];
    va_list args;
    pid_t   child;

    va_start( args, format );
    vsnprintf( text, sizeof( text ), format, args );
    va_end( args );
    Log_Always( "%s", text );
    if ( boxes && ( child = fork() ) >= 0 ) {
        if ( !child ) {
            PortWords_ForBox( text, translated, sizeof( translated ) );
            SayMessage( translated );
            _exit( 1 );
        }
        while ( waitpid( child, NULL, 0 ) < 0 && errno == EINTR ) {
        }
    }
}
#endif

// The box comes from a new run of the program, which takes this one's place: whatever state this one is in, its
// window is gone and the new one starts clean. Also called when the program has faulted.
void Package_SayStop( const char *text )
{
    static char message[2 * PATH_MAX + 1024];
    int         length;

    Watch_End();
    if ( boxes ) {
        unsigned    room = sizeof( message ) - PATH_MAX - 20;

        snprintf( message, room, "%s", text );
        Mods_SayStop( message, room );
        if ( logPath[0] && !Port_OnAndroid() ) {            // there the app has a button for it
            length = strlen( message );
            snprintf( message + length, sizeof( message ) - length, "\n\n" PORT_WORD( "The log: %s" ), logPath );
        }
        PortWords_ForBox( message, translated, sizeof( translated ) );
        SayMessage( translated );
    }
}

void Package_ShowFiles( void )
{
#ifdef __wasm__
    Host_ShowFiles();
#endif
}
