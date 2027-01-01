// main.c -- Setup: with a window for the player, or for a terminal: holmcross-setup --disc=FILE --to=FOLDER
//
// The building is the same (build.h). On Windows there are two programs of the same sources, for one with a window cannot say anything in a terminal: "Holmcross Setup.exe",
// and files/holmcross-setup.exe.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "build.h"
#include "desktop.h"
#include "installed.h"
#include "launcher.h"
#include "system.h"
#include "window.h"
#include "words.h"

static build_t *volatile building;

static void Stop( void )
{
    if ( building ) {
        Build_Stop( building );
    }
}

static int Usage( void )
{
    static const char *const options[][2] = {
        { "--disc=FILE", WORD( "the disc image; --disc=none: the game is built, but not tried out" ) },
        { "--to=FOLDER", WORD( "where the game goes. An older one there is replaced, and only when the new one is ready" ) },
        { "--copy-disc", WORD( "the disc image is copied to that folder; without it the game reads it from where it lies now" ) },
        { "--over-newer", WORD( "a newer game there is replaced as well" ) },
        { "--work=FOLDER", WORD( "where it is built, 1 GB for some minutes (default: a folder in that of the game)" ) },
        { "--jobs=N", WORD( "N programs at a time (default: what the machine has processors and memory for)" ) },
        { "--keep", WORD( "the folder where it was built stays" ) },
        { "--from=FOLDER", WORD( "where the download is (default: where this program is)" ) },
        { "--language=NAME", WORD( "english, french, german, italian or spanish (default: the system's)" ) },
        { "--window", WORD( "the window all the same, with these options chosen already" ) }
    };
    unsigned i;

    fprintf( stderr, "%s\n\n%s\n\n%s holmcross-setup --disc=FILE --to=FOLDER [...]\n",
             Word( "Setup builds the game out of its source. It wants this download, all of it in one folder, and the image of your own disc:\n"
                   "Wild Arms, the American release (the .bin file of 637,163,856 bytes) or a European one. Nothing has to be installed." ),
             Word( "Without options it opens a window. For a terminal:" ), Word( "usage:" ) );
    for ( i = 0; i < sizeof( options ) / sizeof( options[0] ); i++ ) {
        fprintf( stderr, "  %-16s %s\n", options[i][0], Word( options[i][1] ) );
    }
    fprintf( stderr, "\n%s holmcross-setup --remove=FOLDER [--with-disc-copy]\n%s\n", Word( "or:" ),
             Word( "Removes the game in that folder: what is in the list that Setup has written there, and nothing else. Saves, save states, settings, mods and your\n"
                   "disc image stay. --with-disc-copy: a copy of the image that Setup has made there goes too." ) );
    fprintf( stderr, "\n%s holmcross-setup --prepare|--play --disc=FILE --to=FOLDER\n%s\n", Word( "or:" ),
             Word( "For a launcher of games: --prepare builds the game unless it is there already, --play starts it, with whatever options stand behind." ) );
    return 2;
}

static const char *Value( const char *word, const char *name )
{
    int length = strlen( name );

    return !strncmp( word, name, length ) ? word + length : NULL;
}

/* ===== Where the download is ===== */

#ifdef _WIN32
#define LIBRARY     "SDL2.dll"
#else
#define LIBRARY     "libSDL2-2.0.so.0"
#endif

// The folder with parts.txt: "files" beside this program, or its own, or on a Mac the one in the app for such things. "library": where SDL2 is. "beside": where the
// player sees Setup.
static void FindDownload( char *to, char *library, char *beside )
{
    static const char *const folders[][2] = {
        { "/files", "/files/" LIBRARY }, { "", "/" LIBRARY }, { "/../Resources", "/../Frameworks/SDL2.framework/Versions/A/SDL2" }
    };
    char        own[PATH_MOST], path[PATH_MOST + 64];
    unsigned    i;

    System_OwnFolder( own );
    strcpy( to, own );
    strcpy( beside, own );
    *library = 0;
    for ( i = 0; i < sizeof( folders ) / sizeof( folders[0] ); i++ ) {
        snprintf( path, sizeof( path ), "%s%s/parts.txt", own, folders[i][0] );
        if ( System_Look( path, NULL ) == THERE_FILE ) {
            snprintf( path, sizeof( path ), "%s%s", own, folders[i][0] );
            System_Whole( path, to );
            snprintf( path, sizeof( path ), "%s%s", own, folders[i][1] );
            System_Whole( path, library );
            break;
        }
    }
    if ( i == 2 ) {                                         // Holmcross Setup.app/Contents/MacOS
        for ( i = 0; i < 3 && strrchr( beside, '/' ) > beside; i++ ) {
            *strrchr( beside, '/' ) = 0;
        }
    }
}

/* ===== In a terminal ===== */

static int InTerminal( const order_t *order )
{
    static progress_t   now;
    int                 stage = -1, tenth = -1;
    double              said = 0;

    building = Build_Start( order );
    System_OnStop( Stop );
    do {
        System_Sleep( 100 );
        Build_Look( building, &now );
        if ( now.stage != (stage_t)stage ) {
            stage = now.stage;
            tenth = -1;
            printf( "%6.1f s  %s\n", now.seconds, Word( Build_StageName( now.stage ) ) );
        }
        // a line for each tenth of a stage, and for every ten seconds: good for a file as well as for a terminal
        if ( now.result == BUILD_RUNS && now.total && ( now.done * 10 / now.total != tenth || now.seconds - said >= 10 ) ) {
            tenth = now.done * 10 / now.total;
            said = now.seconds;
            printf( "%6.1f s    ", now.seconds );
            printf( Word( "%d of %d" ), now.done, now.total );
            printf( "%s%s\n", *now.doing ? "  " : "", now.doing );
        }
        fflush( stdout );
    } while ( now.result == BUILD_RUNS );
    Build_Close( building );

    if ( now.result == BUILD_DONE ) {
        printf( "\n" );
        printf( Word( "Done, in %.0f seconds. The game is in: %s" ), now.seconds, order->game );
        printf( "\n%s%s", order->copyDisc ? "" : order->disc ? Word( "It reads the disc image from where it lies now: please leave it there." ) :
                Word( "It looks for the disc image in the same folder." ), order->copyDisc ? "" : "\n" );
        return 0;
    }
    if ( now.result == BUILD_STOPPED ) {
        printf( "\n%s\n", Word( "Stopped. An older game is as it was." ) );
        return 3;
    }
    printf( "\n%s\n", now.message );
    if ( *now.log && !strstr( now.message, now.log ) ) {
        printf( "\n%s %s\n", Word( "What was done is in:" ), now.log );
    }
    return 1;
}

static int RemoveInTerminal( const char *folder, int withDisc )
{
    static char game[PATH_MOST], data[PATH_MOST], why[PATH_MOST + 1000];
    static plan_t plan;
    int         isFolderLeft;

    System_Whole( folder, game );
    if ( !Installed_Plan( game, &plan, why, sizeof( why ) ) || !Installed_Remove( game, withDisc, &isFolderLeft, why, sizeof( why ) ) ) {
        printf( "%s\n", why );
        return 1;
    }
    Desktop_DataFolder( data );
    printf( Word( "Holmcross %s has been removed: %d files." ), plan.version, plan.files );
    printf( "\n" );
    if ( *plan.entry ) {
        printf( Word( "%s has been removed too." ), plan.entry );
        printf( "\n" );
    }
    if ( plan.others ) {
        printf( Word( "%d other files or folders are as they were: %s" ), plan.others, plan.otherNames );
        printf( "%s\n", plan.others > 4 ? ", ..." : "" );
    }
    if ( plan.hasDiscCopy ) {
        printf( "%s\n", withDisc ? Word( "The copy of the disc image has been removed too." ) : Word( "The copy of the disc image is still there." ) );
    }
    printf( "%s %s\n", isFolderLeft ? Word( "The folder is still there:" ) : Word( "The folder is gone:" ), game );
    printf( "%s %s\n", Word( "Saves, save states, settings and mods are still in:" ), data );
    return 0;
}

// For "--play": everything that is not for us is for the game. -1: there is none.
static int Play( int argc, char **argv, order_t *order )
{
    char        **options = calloc( argc, sizeof( *options ) );
    const char  *value;
    int         i, count = 0, result;

    for ( i = 1; i < argc; i++ ) {
        if ( ( value = Value( argv[i], "--disc=" ) ) ) {
            order->disc = *value ? value : NULL;
        } else if ( ( value = Value( argv[i], "--to=" ) ) ) {
            order->game = value;
        } else if ( strcmp( argv[i], "--play" ) ) {
            options[count++] = argv[i];
        }
    }
    result = order->game && *order->game ? Launcher_Play( order->game, order->disc, options, count ) : Usage();
    free( options );
    return result;
}

static int Has( int argc, char **argv, const char *word )
{
    int i;

    for ( i = 1; i < argc; i++ ) {
        if ( !strcmp( argv[i], word ) ) {
            return 1;
        }
    }
    return 0;
}

int main( int argc, char **argv )
{
    static char     download[PATH_MOST], library[PATH_MOST], beside[PATH_MOST];
    order_t         order = { .download = download };
    const char      *value, *script = NULL, *remove = NULL, *why;
    int             i, wantsWindow = 0, withDiscCopy = 0, prepares = 0, options = 0, result;

    argv = System_Words( &argc, argv );
    Words_Choose( NULL );
    FindDownload( download, library, beside );
    if ( Has( argc, argv, "--play" ) ) {
        result = Play( argc, argv, &order );
        if ( result >= 0 ) {
            return result;
        }
        wantsWindow = 1;                                                // there is no game yet: the window can build it
        argc = 1;
    }
    for ( i = 1; i < argc; i++, options++ ) {
        if ( ( value = Value( argv[i], "--disc=" ) ) ) {
            order.disc = value;
        } else if ( ( value = Value( argv[i], "--to=" ) ) ) {
            order.game = value;
        } else if ( ( value = Value( argv[i], "--work=" ) ) ) {
            order.work = value;
        } else if ( ( value = Value( argv[i], "--from=" ) ) ) {
            order.download = value;
        } else if ( ( value = Value( argv[i], "--jobs=" ) ) ) {
            order.jobs = atoi( value );
        } else if ( ( value = Value( argv[i], "--script=" ) ) ) {       // rehearse.c
            script = value;
        } else if ( ( value = Value( argv[i], "--remove=" ) ) && *value ) {
            remove = value;
        } else if ( ( value = Value( argv[i], "--language=" ) ) ) {
            if ( !Words_Choose( value ) ) {
                return Usage();
            }
            options--;                                                  // the window comes all the same
        } else if ( !strcmp( argv[i], "--with-disc-copy" ) ) {
            withDiscCopy = 1;
        } else if ( !strcmp( argv[i], "--over-newer" ) ) {
            order.overNewer = 1;
        } else if ( !strcmp( argv[i], "--copy-disc" ) ) {
            order.copyDisc = 1;
        } else if ( !strcmp( argv[i], "--keep" ) ) {
            order.keep = 1;
        } else if ( !strcmp( argv[i], "--prepare" ) ) {
            prepares = 1;
        } else if ( !strcmp( argv[i], "--window" ) ) {
            wantsWindow = 1;
        } else if ( Value( argv[i], "-psn_" ) ) {                       // an older Finder says who it has started
            options--;
        } else {
            return Usage();
        }
    }
    if ( remove ) {
        return options > 1 + withDiscCopy ? Usage() : RemoveInTerminal( remove, withDiscCopy );
    }
    if ( prepares && order.game && *order.game ) {
        order.disc = order.disc && *order.disc ? order.disc : NULL;
        System_OnStop( Stop );
        return Launcher_Prepare( &order, &building );
    }
    if ( script || wantsWindow || !options ) {
        wishes_t wishes = { .download = order.download, .beside = beside, .disc = order.disc, .game = order.game, .copyDisc = order.copyDisc, .overNewer = order.overNewer, .jobs = order.jobs, .keep = order.keep };

        if ( script ) {
            return Rehearse_Run( &wishes, order.download, script );
        }
        if ( !Desktop_HasScreen() ) {
            return Usage();
        }
        result = Window_Run( &wishes, order.download, library, &why );
        if ( result < 0 ) {
            fprintf( stderr, "%s\n", why );
            Desktop_Say( why );
            return 1;
        }
        return result;
    }
    if ( !order.disc || !*order.disc || !order.game || !*order.game ) {
        return Usage();
    }
    if ( !strcmp( order.disc, "none" ) ) {
        order.disc = NULL;
    }
    return InTerminal( &order );
}
