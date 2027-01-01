// launcher.c -- launcher.h
//
// What a launcher reads are lines of two kinds, in English words that are not for the player but for it:
//     progress 0.25 Building the game: 120 of 480     from 0 to 1; what stands behind it is for the player. As long as the number stays the same we only look, and it shows no window
//     wrong-input game This file is packed. ...       the file that the player has chosen is not the right one, and why: it asks for another
// Of everything else it shows the last lines when we end with something else than 0, so the reason comes last.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "desktop.h"
#include "installed.h"
#include "launcher.h"
#include "system.h"
#include "words.h"

#define LOOKING     0.01

static int Failed( const char *message )
{
    printf( "%s\n", message );
    fflush( stdout );
    return 1;
}

// The message has several lines, and this is one.
static int WrongDisc( char *message )
{
    char *from, *to = message;

    for ( from = message; *from; from++ ) {
        if ( *from != '\n' ) {
            *to++ = *from;
        } else if ( to > message && to[-1] != ' ' ) {
            *to++ = ' ';
        }
    }
    *to = 0;
    printf( "wrong-input game %s\n", message );
    fflush( stdout );
    return 1;
}

// Of an earlier building that was ended from outside. The next one takes that away.
static int HasRest( const char *game )
{
    static const char *const    names[] = { "setup-work", "setup-new", "setup-old" };
    char                        path[PATH_MOST];
    int                         i;

    for ( i = 0; i < 3; i++ ) {
        snprintf( path, sizeof( path ), "%.4000s/%s", game, names[i] );
        if ( System_Look( path, NULL ) != THERE_NOT ) {
            return 1;
        }
    }
    return 0;
}

static int IsBuilt( const order_t *order, const char *disc )
{
    static char game[PATH_MOST], noted[PATH_MOST];
    char        version[32];

    System_Whole( order->game, game );
    return Build_ReadVersion( order->download, version, sizeof( version ) ) && !HasRest( game ) && Installed_IsWhole( game, version )
           && ( !disc || ( Installed_NotedDisc( game, noted ) && !strcmp( noted, disc ) ) );
}

// How far all of it is. Building takes about four fifths of the time.
static double Progress( const progress_t *now )
{
    static const double ends[] = { LOOKING, 0.05, 0.1, 0.87, 0.98, 1 };
    double              from = now->stage ? ends[now->stage - 1] : LOOKING;

    return now->total ? from + ( ends[now->stage] - from ) * now->done / now->total : from;
}

static void PrintLog( const char *path )
{
    file_t  *file = *path ? System_Open( path, 0, 0 ) : NULL;
    char    bytes[4096];
    int     n;

    while ( file && ( n = System_Read( file, bytes, sizeof( bytes ) ) ) > 0 ) {
        fwrite( bytes, 1, n, stdout );
    }
    if ( file ) {
        System_Close( file );
        printf( "\n" );
    }
}

int Launcher_Prepare( const order_t *wanted, build_t *volatile *building )
{
    static char         disc[PATH_MOST], message[MESSAGE_MOST];
    static progress_t   now;
    order_t             order = *wanted;
    double              said = -1;
    stage_t             stage = STAGE_CHECK;
    build_t             *at;

    printf( "progress %.2f %s\n", LOOKING, Word( Build_StageName( STAGE_DISC ) ) );
    fflush( stdout );
    if ( order.disc ) {
        Build_FindDisc( order.disc, disc );
        if ( !Build_DiscLooksRight( disc, message, sizeof( message ) ) ) {
            return WrongDisc( message );
        }
    }
    if ( IsBuilt( &order, order.disc ? disc : NULL ) ) {
        printf( "progress 1 Already built\n" );
        return 0;
    }
    if ( !order.disc ) {
        snprintf( message, sizeof( message ), "%s", Word( "It has to be the .bin file of your own disc of Wild Arms: the American release (637,163,856 bytes) or a European one." ) );
        return WrongDisc( message );
    }

    order.overNewer = 1;                                                    // which version it is to be, the player has told the launcher
    *building = Build_Start( &order );
    do {
        System_Sleep( 100 );
        Build_Look( *building, &now );
        if ( now.result == BUILD_RUNS && ( now.stage != stage || Progress( &now ) >= said + 0.005 ) ) {
            stage = now.stage;
            said = Progress( &now );
            printf( "progress %.3f %s", said, Word( Build_StageName( stage ) ) );
            if ( now.total ) {
                printf( ": " );
                printf( Word( "%d of %d" ), now.done, now.total );
            }
            printf( "\n" );
            fflush( stdout );
        }
    } while ( now.result == BUILD_RUNS );
    at = *building;
    *building = NULL;                                                       // for whoever wants it stopped now
    Build_Close( at );

    if ( now.result == BUILD_DONE ) {
        printf( "progress 1 %s\n", Word( Build_StageName( STAGE_PLACE ) ) );
        return 0;
    }
    if ( now.result == BUILD_STOPPED ) {
        return Failed( Word( "Stopped. An older game is as it was." ) );
    }
    PrintLog( now.log );
    return now.stage == STAGE_DISC ? WrongDisc( now.message ) : Failed( now.message );
}

int Launcher_Play( const char *game, const char *disc, char **options, int count )
{
    static char whole[PATH_MOST], program[PATH_MOST], path[PATH_MOST], option[PATH_MOST + 10];
    const char  **words = calloc( count + 3, sizeof( *words ) );
    int         at = 0;

    System_Whole( game, whole );
    if ( !Installed_Program( whole, program ) ) {
        free( words );
        return -1;
    }
    words[at++] = program;
    if ( disc ) {
        Build_FindDisc( disc, path );
        snprintf( option, sizeof( option ), "--disc=%s", path );
        words[at++] = option;
    }
    memcpy( words + at, options, count * sizeof( *words ) );
    at = System_Become( words );
    snprintf( path, sizeof( path ), "%s (%s):\n%s", Word( "This cannot be started" ), System_Why(), program );
    free( words );
    if ( at < 0 ) {
        fprintf( stderr, "%s\n", path );
        Desktop_Say( path );
        return 1;
    }
    return at;
}
