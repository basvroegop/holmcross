// build.c -- the whole of the building, stage by stage, in a thread of its own; and what all of its parts want: progress, the log, words for the player
//
// Three folders come to be in the game's folder while it works, and are gone afterwards: setup-work, where it is built; setup-new, the finished game; setup-old, where
// what is replaced waits until the new one is in its place. An older game is not touched before the last stage, and comes back when that one fails.
//
// The game finds its disc image beside itself, when it has been copied there, or by a text of ours with the path of it (disc.txt; port/sys/package.c).
//
// In the app for Android it is the same but for the folders (build.h): what was built stays for going on, and one library is all that is put in its place.
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "installed.h"
#include "parts.h"
#include "words.h"
#include "../sys/places.h"
#include "../rcheevos/src/rhash/md5.h"

#define DISC_SUM        "19f6de83eb8b7525d7bf8eb27566ce30"
#define MARK            "setup-lock.txt"        // in the folder where it is built: whoever has it open builds, and what lies beside it is Setup's own (installed.c knows it too)
#define UNPACKED        "unpacked.txt"          // there too, in an app: which kit the files are of, once all of them are there
#define MB              1048576
#define PIECE           ( 4 * MB )              // read at once
#define MOST_LOGGED     ( 256 * 1024 )          // of what one program says
#define MOST_ARCHIVES   4
#define MOST_FINISHES   4
#define MOST_LINKS      8
#define MOST_NAMES      64                      // at the top of the game's folder

// parts.txt, which is beside the archives: "NAME VALUE..." on each line, apart by tabs
typedef struct {
    char        *text;
    const char  *archives[MOST_ARCHIVES], *sums[MOST_ARCHIVES];
    long long   sizes[MOST_ARCHIVES];
    int         archiveCount;
    int         diskMB, gameMB;                 // what the work needs, and what the game takes
    int         longest;                        // name of a file in the folder where it is built
    const char  *version;                       // of the game, "0.1.0"
    const char  *program, *programTo;           // what the steps make, and where it goes in the game's folder
    char        *finishes[MOST_FINISHES];       // programs of the system that do something to the finished game
    int         finishCount;
    const char  *links[MOST_LINKS], *linksTo[MOST_LINKS];       // in an app: what the steps call a program, and its name among the app's own
    int         linkCount;
    const char  *trial;                         // in an app: the program that starts the new game to try it out
    char        kit[33];                        // the checksum of this text, which has those of all others in it
} parts_t;

struct build {
    order_t         order;                      // with whole paths; the texts are "paths"
    char            paths[4][PATH_MOST];        // download, game, work, disc
    char            fresh[PATH_MOST], old[PATH_MOST], logPath[PATH_MOST];
    parts_t         parts;
    runner_t        *thread;
    volatile int    stop;
    double          begun;
    file_t          *log, *claim;
    int             madeGame;                   // the game's folder was not there before
    int             release;                    // of the disc image (../sys/anydisc.h)...
    long long       discBytes;                  // ...and how many bytes the disc has
    int             goesOn;                     // in an app: what an earlier building has done is still there
    lock_t          *lock;                      // over the next one
    progress_t      progress;
};

/* ===== What the parts want ===== */

int Build_IsStopped( build_t *build )
{
    return build->stop;
}

void Build_Count( build_t *build, int done, int total )
{
    System_Lock( build->lock );
    build->progress.done = done < total ? done : total;
    build->progress.total = total;
    System_Unlock( build->lock );
}

void Build_Doing( build_t *build, const char *text )
{
    System_Lock( build->lock );
    snprintf( build->progress.doing, sizeof( build->progress.doing ), "%s", text );
    System_Unlock( build->lock );
}

void Build_Jobs( build_t *build, int jobs )
{
    System_Lock( build->lock );
    build->progress.jobs = jobs;
    System_Unlock( build->lock );
}

static void SetStage( build_t *build, stage_t stage )
{
    Build_Count( build, 0, 0 );
    Build_Doing( build, "" );
    System_Lock( build->lock );
    build->progress.stage = stage;
    System_Unlock( build->lock );
    Build_Log( build, "\n== %s (%.1f s)\n", Build_StageName( stage ), System_Now() - build->begun );
}

// The log is for sending: where the player's folders are, and so what the player is called, is not in it.
static int IsPath( const char *text, const char *path )
{
    int length = 0;

    for ( ; *path; path++, length++ ) {
        char a = text[length] == '\\' ? '/' : text[length];

        if ( a != *path ) {
            return 0;
        }
    }
    return length;
}

static void WriteHidden( build_t *build, const char *text )
{
    static const char *const names[] = { "{work}", "{game}", "{disc}", "{download}" };
    const char  *paths[] = { build->order.work, build->order.game, build->order.disc, build->order.download }, *from = text;
    int         i, length;

    if ( !build->log ) {
        return;
    }
    for ( ; *text; text++ ) {
        for ( i = 0; i < 4; i++ ) {
            length = paths[i] && strlen( paths[i] ) > 1 ? IsPath( text, paths[i] ) : 0;
            if ( length ) {
                System_Write( build->log, from, text - from );
                System_Write( build->log, names[i], strlen( names[i] ) );
                from = text + length;
                text = from - 1;
                break;
            }
        }
    }
    System_Write( build->log, from, text - from );
}

void Build_Log( build_t *build, const char *fmt, ... )
{
    char    text[PATH_MOST + 512];
    va_list args;

    va_start( args, fmt );
    vsnprintf( text, sizeof( text ), fmt, args );
    va_end( args );
    WriteHidden( build, text );
}

void Build_LogFile( build_t *build, const char *path )
{
    file_t  *file = System_Open( path, 0, 0 );
    char    *text = malloc( MOST_LOGGED + 1 );
    int     size = file ? System_Read( file, text, MOST_LOGGED ) : 0;

    if ( size > 0 ) {
        text[size] = 0;
        WriteHidden( build, text );
        WriteHidden( build, size == MOST_LOGGED ? "\n(and more)\n" : text[size - 1] == '\n' ? "" : "\n" );
    }
    free( text );
    if ( file ) {
        System_Close( file );
        System_RemoveTree( path );
    }
}

// english: for the log; text: for the player. Only the first is shown.
static int Fail( build_t *build, const char *english, const char *text )
{
    char    *message = build->progress.message;
    int     length;

    System_Lock( build->lock );
    if ( !*message ) {
        snprintf( message, sizeof( build->progress.message ), "%s", text );
        for ( length = strlen( message ); length && message[length - 1] == '\n'; ) {
            message[--length] = 0;
        }
    }
    System_Unlock( build->lock );
    Build_Log( build, "FAILED: %s\n", english );
    return 0;
}

int Build_IsInApp( const build_t *build )
{
    return build->order.programs != NULL;
}

// What the player and the log are told, from a format in both languages. The two have the same signs in the same order: port/tools/words.c sees to it.
#define FILL( english, text, fmt ) { \
    va_list args; \
\
    va_start( args, fmt ); \
    vsnprintf( english, sizeof( english ), fmt, args ); \
    va_end( args ); \
    va_start( args, fmt ); \
    vsnprintf( text, sizeof( text ), Word( fmt ), args ); \
    va_end( args ); \
}

int Build_Fail( build_t *build, const char *fmt, ... )
{
    char english[MESSAGE_MOST], text[MESSAGE_MOST];

    FILL( english, text, fmt );
    return Fail( build, english, text );
}

int Build_FailDownload( build_t *build, const char *fmt, ... )
{
    char english[MESSAGE_MOST], text[MESSAGE_MOST];

    FILL( english, text, fmt );
    if ( !Build_IsInApp( build ) ) {
        return Fail( build, english, text );
    }
    Build_Log( build, "%s\n", english );
    return Build_Fail( build, "Something of this app is missing or damaged. Please install the app once more, over this one: your saves stay as they are." );
}

int Build_FailFile( build_t *build, const char *what, const char *path )
{
    char        english[MESSAGE_MOST], text[MESSAGE_MOST];
    const char  *fmt;
    why_t       kind = System_WhyKind();

    Build_Log( build, "%s: %s (%s)\n", path, what, System_Why() );
    if ( kind == WHY_FULL ) {
        return Build_Fail( build, "The disk is full. Please make some room, about %d MB, and try again.", build->parts.diskMB + build->parts.gameMB );
    }
    if ( Build_IsInApp( build ) || ( kind != WHY_DENIED && kind != WHY_BUSY ) ) {               // these two are about folders that one can choose
        fmt = "%s (%s):\n%s";
        snprintf( english, sizeof( english ), fmt, what, System_Why(), path );
        snprintf( text, sizeof( text ), fmt, Word( what ), System_Why(), path );
        return Fail( build, english, text );
    }
    fmt = kind == WHY_DENIED ? WORD( "%s, for the system does not allow it:\n%s\n\nPlease choose a folder of your own, such as one in your home folder. A virus scanner that guards folders can "
                                     "be the reason too." )
                             : WORD( "%s, for another program is using it:\n%s\n\nPlease close the game, and other windows that show this folder, and try again." );
    snprintf( english, sizeof( english ), fmt, what, path );
    snprintf( text, sizeof( text ), Word( fmt ), Word( what ), path );
    return Fail( build, english, text );
}

char *Build_ReadText( build_t *build, const char *path )
{
    long long   size = 0;
    file_t      *file = System_Look( path, &size ) == THERE_FILE ? System_Open( path, 0, 0 ) : NULL;
    char        *text = file ? malloc( size + 1 ) : NULL, *from, *to;

    if ( !text || System_Read( file, text, size ) != size ) {
        Build_FailFile( build, WORD( "This cannot be read" ), path );
        free( text );
        text = NULL;
    } else {
        text[size] = 0;
        for ( from = to = text; *from; from++ ) {
            if ( *from != '\r' ) {
                *to++ = *from;
            }
        }
        *to = 0;
    }
    if ( file ) {
        System_Close( file );
    }
    return text;
}

/* ===== The download ===== */

static void Digits( const unsigned char *digest, char *to )
{
    int i;

    for ( i = 0; i < 16; i++ ) {
        sprintf( to + 2 * i, "%02x", digest[i] );
    }
}

static void SumOfText( const char *text, char *to )
{
    unsigned char   digest[16];
    md5_state_t     state;

    md5_init( &state );
    md5_append( &state, (const unsigned char *)text, strlen( text ) );
    md5_finish( &state, digest );
    Digits( digest, to );
}

static int ReadParts( build_t *build )
{
    parts_t *parts = &build->parts;
    char    path[PATH_MOST], *line, *next;

    snprintf( path, sizeof( path ), "%s/parts.txt", build->order.download );
    if ( System_Look( path, NULL ) != THERE_FILE ) {
        return Build_FailDownload( build, "Files of the download are missing. Please unpack all of it into one folder, and start Setup there.\n(%s)", path );
    }
    parts->text = Build_ReadText( build, path );
    if ( parts->text ) {
        SumOfText( parts->text, parts->kit );
    }
    for ( line = parts->text; line && *line; line = next ) {
        char *words[4] = {}, *p = line;
        int  count;

        next = line + strcspn( line, "\n" );
        if ( *next ) {
            *next++ = 0;
        }
        if ( !strncmp( line, "finish\t", 7 ) && parts->finishCount < MOST_FINISHES ) {
            parts->finishes[parts->finishCount++] = line + 7;
            continue;
        }
        for ( count = 0; count < 4 && p; count++ ) {
            words[count] = p;
            p = strchr( p, '\t' );
            if ( p ) {
                *p++ = 0;
            }
        }
        if ( !strcmp( line, "archive" ) && count == 4 && parts->archiveCount < MOST_ARCHIVES ) {
            parts->archives[parts->archiveCount] = words[1];
            parts->sizes[parts->archiveCount] = atoll( words[2] );
            parts->sums[parts->archiveCount++] = words[3];
        } else if ( !strcmp( line, "disk" ) && count == 3 ) {
            parts->diskMB = atoi( words[1] );
            parts->gameMB = atoi( words[2] );
        } else if ( !strcmp( line, "version" ) && count == 2 ) {
            parts->version = words[1];
        } else if ( !strcmp( line, "longest" ) && count == 2 ) {
            parts->longest = atoi( words[1] );
        } else if ( !strcmp( line, "program" ) && count == 3 ) {
            parts->program = words[1];
            parts->programTo = words[2];
        } else if ( !strcmp( line, "link" ) && count == 3 && parts->linkCount < MOST_LINKS ) {
            parts->links[parts->linkCount] = words[1];
            parts->linksTo[parts->linkCount++] = words[2];
        } else if ( !strcmp( line, "trial" ) && count == 2 ) {
            parts->trial = words[1];
        }
    }
    return parts->text && ( ( parts->archiveCount && parts->program && parts->version ) || Build_FailDownload( build, "The download is damaged (parts.txt). Please load it once more." ) );
}

// The checksum of a file; "to" gets 32 digits. The stage counts MB: "before" of the files that came earlier, of "whole" in all.
static int SumOf( build_t *build, const char *path, char *to, int before, int whole )
{
    file_t          *file = System_Open( path, 0, 0 );
    unsigned char   *bytes, digest[16];
    md5_state_t     state;
    long long       done = 0;
    int             n = 0;

    if ( !file ) {
        return Build_FailFile( build, WORD( "This cannot be read" ), path );
    }
    bytes = malloc( PIECE );
    md5_init( &state );
    while ( !Build_IsStopped( build ) && ( n = System_Read( file, bytes, PIECE ) ) > 0 ) {
        md5_append( &state, bytes, n );
        done += n;
        Build_Count( build, before + done / MB, whole );
    }
    md5_finish( &state, digest );
    Digits( digest, to );
    free( bytes );
    System_Close( file );
    return n >= 0 ? !Build_IsStopped( build ) : Build_FailFile( build, WORD( "This cannot be read" ), path );
}

static int CheckArchives( build_t *build )
{
    int i, before = 0, whole = 0;

    for ( i = 0; i < build->parts.archiveCount; i++ ) {
        whole += build->parts.sizes[i] / MB;
    }
    for ( i = 0; i < build->parts.archiveCount; i++ ) {
        char        path[PATH_MOST], sum[33];
        long long   size = -1;

        snprintf( path, sizeof( path ), "%s/%s", build->order.download, build->parts.archives[i] );
        if ( System_Look( path, &size ) != THERE_FILE ) {
            return Build_FailDownload( build, "A file of the download is missing. Please unpack all of it into one folder, and start Setup there.\n(%s)", path );
        }
        if ( size == build->parts.sizes[i] && !SumOf( build, path, sum, before, whole ) ) {
            return 0;
        }
        if ( size != build->parts.sizes[i] || strcmp( sum, build->parts.sums[i] ) ) {
            return Build_FailDownload( build, "A file of the download is damaged. Please load the download once more.\n(%s)", path );
        }
        before += size / MB;
    }
    return 1;
}

/* ===== The disc image ===== */

static int EndsWith( const char *path, const char *end )
{
    int at = strlen( path ) - strlen( end ), i;

    for ( i = 0; at >= 0 && end[i]; i++ ) {
        if ( ( path[at + i] | 0x20 ) != ( end[i] | 0x20 ) ) {
            return 0;
        }
    }
    return at >= 0;
}

// The first file that a .cue names, which lies beside it: FILE "Wild Arms (USA).bin" BINARY
static void DiscOfCue( const char *cue, char *to )
{
    file_t  *file = System_Open( cue, 0, 0 );
    char    text[4096], *name, *end;
    int     size = file ? System_Read( file, text, sizeof( text ) - 1 ) : 0, length = strrchr( cue, '/' ) ? strrchr( cue, '/' ) + 1 - cue : 0;

    if ( file ) {
        System_Close( file );
    }
    text[size > 0 ? size : 0] = 0;
    name = strstr( text, "FILE \"" );
    end = name ? strchr( name + 6, '"' ) : NULL;
    if ( end ) {                                                            // a folder in it is of the machine where the image was made
        *end = 0;
        for ( name = end; name[-1] != '"' && name[-1] != '/' && name[-1] != '\\'; name-- ) {
        }
        snprintf( to, PATH_MOST, "%.*s%s", length, cue, name );
    }
}

void Build_FindDisc( const char *path, char *to )
{
    System_Whole( path, to );
    if ( EndsWith( to, ".cue" ) ) {
        char cue[PATH_MOST];

        strcpy( cue, to );
        DiscOfCue( cue, to );
        if ( System_Look( to, NULL ) == THERE_NOT ) {
            strcpy( to, cue );                                              // and Build_DiscLooksRight says what is wrong with it
        }
    }
}

static int ReadImage( void *of, long long at, void *to, int size )
{
    return System_Seek( of, at ) && System_Read( of, to, size ) == size;
}

imageKind_t Build_LookAtDisc( const char *path, int *release, long long *bytes )
{
    long long   size = 0;
    int         isFile = System_Look( path, &size ) == THERE_FILE;
    file_t      *file;
    imageKind_t kind;

    if ( isFile && size == AMERICAN_BYTES ) {                               // the checksum will tell
        *release = AMERICAN_RELEASE;
        *bytes = size;
        return IMAGE_RIGHT;
    }
    file = System_Open( path, 0, 0 );
    kind = file ? AnyDisc_Look( ReadImage, file, release, bytes ) : IMAGE_NOT_RAW;
    if ( file ) {
        System_Close( file );
    }
    return kind == IMAGE_RIGHT && *release == AMERICAN_RELEASE && ( isFile || *bytes != AMERICAN_BYTES ) ? IMAGE_OTHER : kind;     // of the American one there is one size
}

int Build_DiscLooksRight( const char *path, char *message, int size )
{
    const char  *wanted = Word( "It has to be the .bin file of your own disc of Wild Arms: the American release (637,163,856 bytes) or a European one." );
    long long   bytes = 0, whole;
    there_t     there = System_Look( path, &bytes );
    file_t      *file = there == THERE_FOLDER || there == THERE_NOT ? NULL : System_Open( path, 0, 0 );
    int         release;
    imageKind_t kind = IMAGE_NOT_RAW;

    if ( file ) {
        System_Close( file );
        kind = Build_LookAtDisc( path, &release, &whole );
    }
    if ( kind == IMAGE_RIGHT ) {
        return 1;
    }
    if ( there == THERE_NOT ) {
        snprintf( message, size, Word( "There is no such file:\n%s" ), path );
    } else if ( there == THERE_FOLDER ) {
        snprintf( message, size, Word( "This is a folder:\n%s\n\n%s" ), path, wanted );
    } else if ( !file ) {
        snprintf( message, size, Word( "This file cannot be read (%s):\n%s" ), System_Why(), path );
    } else if ( EndsWith( path, ".cue" ) ) {
        snprintf( message, size, Word( "This is the small .cue file, which only describes the disc. The large .bin file that belongs to it is not beside it. Please choose that one.\n\n%s" ),
                  wanted );
    } else if ( EndsWith( path, ".zip" ) || EndsWith( path, ".7z" ) || EndsWith( path, ".rar" ) ) {
        snprintf( message, size, Word( "This file is packed. Please unpack it first, and choose the .bin file in it.\n\n%s" ), wanted );
    } else if ( EndsWith( path, ".chd" ) || EndsWith( path, ".pbp" ) || EndsWith( path, ".iso" ) || EndsWith( path, ".img" ) || EndsWith( path, ".ecm" ) ) {
        snprintf( message, size, Word( "This is another kind of disc image than the game can read. %s" ), wanted );
    } else {
        snprintf( message, size, kind == IMAGE_SHORT ? Word( "This file has only %lld bytes: it is not the whole disc. Is it still being copied? %s" )
                                                     : Word( "This file, of %lld bytes, is another disc, or not a whole one. %s" ), bytes, wanted );
    }
    return 0;
}

// Of the European releases we have not had all, so there is no checksum to compare with. But each sector with data has one of its own.
static int CheckSectors( build_t *build )
{
    enum { AT_ONCE = PIECE / IMAGE_SECTOR };
    file_t          *file = System_Open( build->order.disc, 0, 0 );
    unsigned char   *sectors = malloc( AT_ONCE * IMAGE_SECTOR );
    int             whole = build->discBytes / IMAGE_SECTOR, done = 0, damaged = 0, count = 0, i;

    for ( ; file && done < whole && !Build_IsStopped( build ); done += count ) {
        count = System_Read( file, sectors, AT_ONCE * IMAGE_SECTOR ) / IMAGE_SECTOR;
        if ( count <= 0 ) {
            break;
        }
        for ( i = 0; i < count && done + i < whole; i++ ) {
            damaged += AnyDisc_IsDamaged( sectors + i * IMAGE_SECTOR );
        }
        Build_Count( build, ( done + count ) * (long long)IMAGE_SECTOR / MB, build->discBytes / MB );
    }
    free( sectors );
    if ( file ) {
        System_Close( file );
    }
    if ( Build_IsStopped( build ) ) {
        return 0;
    }
    if ( done < whole ) {
        return Build_FailFile( build, WORD( "This cannot be read" ), build->order.disc );
    }
    Build_Log( build, "the %s release, %s; %d of %d sectors do not have their checksum\n", languageReleases[build->release].name, languageReleases[build->release].serial, damaged,
               whole );
    if ( damaged ) {
        return Build_Fail( build, "In this disc image %d of %d parts are damaged, or have been changed. Please make a new one of your disc.\n%s", damaged, whole,
                           Build_IsInApp( build ) ? "" : build->order.disc );
    }
    return 1;
}

static int CheckDisc( build_t *build )
{
    char sum[33];

    if ( build->release != AMERICAN_RELEASE ) {
        return CheckSectors( build );
    }
    if ( !SumOf( build, build->order.disc, sum, 0, AMERICAN_BYTES / MB ) ) {
        return 0;
    }
    if ( strcmp( sum, DISC_SUM ) && Build_IsInApp( build ) ) {
        return Build_Fail( build, "The disc image in this app is damaged (checksum %s). Please choose the disc image once more.", sum );
    }
    if ( strcmp( sum, DISC_SUM ) ) {
        return Build_Fail( build, "This disc image has the right size, but something in it is different (checksum %s). It may be damaged, or have been changed. "
                           "Please make a new one of your disc.\n%s", sum, build->order.disc );
    }
    return 1;
}

/* ===== The folders ===== */

int Build_FolderLooksRight( const char *path, char *message, int size )
{
    char whole[PATH_MOST];

    System_Whole( path, whole );
    if ( System_IsSystems( whole ) ) {
        snprintf( message, size, Word( "This folder belongs to the system, and Setup leaves those alone:\n%s\n\nPlease choose a folder of your own, such as one in your home folder." ), whole );
        return 0;
    }
    return 1;
}

int Build_ReadVersion( const char *download, char *to, int size )
{
    char        path[PATH_MOST], text[4096], *at;
    file_t      *file;
    int         length;

    snprintf( path, sizeof( path ), "%.4000s/parts.txt", download );
    file = System_Open( path, 0, 0 );
    length = file ? System_Read( file, text, sizeof( text ) - 1 ) : 0;
    if ( file ) {
        System_Close( file );
    }
    text[length > 0 ? length : 0] = 0;
    at = strstr( text, "version\t" );
    snprintf( to, size, "%.*s", at ? (int)strcspn( at + 8, "\r\n" ) : 0, at ? at + 8 : "" );
    return *to != 0;
}

typedef struct {
    int     count;
    char    names[MOST_NAMES][260];
} names_t;

static void AddName( const char *name, void *data )
{
    names_t *to = data;

    if ( to->count < MOST_NAMES ) {
        snprintf( to->names[to->count], sizeof( to->names[0] ), "%s", name );
        to->count += strcmp( name, ".DS_Store" ) && strcmp( name, "desktop.ini" );
    }
}

static int Has( const char *folder, const char *name )
{
    char path[PATH_MOST];

    snprintf( path, sizeof( path ), "%s/%s", folder, name );
    return System_Look( path, NULL ) != THERE_NOT;
}

static void EmptyWork( build_t *build, const char *except )
{
    names_t *names = calloc( 1, sizeof( *names ) );
    char    path[PATH_MOST];
    int     i, again;

    do {
        names->count = again = 0;
        System_List( build->order.work, AddName, names );
        for ( i = 0; i < names->count; i++ ) {
            if ( strcmp( names->names[i], MARK ) && ( !except || strcmp( names->names[i], except ) ) ) {
                snprintf( path, sizeof( path ), "%s/%s", build->order.work, names->names[i] );
                again |= System_RemoveTree( path ) && names->count == MOST_NAMES;
            }
        }
    } while ( again );
    free( names );
}

// What is in the folder already: a game that runs, or a newer one, or a disc image that is not ours to replace.
static int CheckGame( build_t *build )
{
    const char  *game = build->order.game;
    char        path[PATH_MOST];
    long long   size = 0;
    version_t   version;

    Installed_Version( game, &version );
    if ( version.isThere ) {
        Build_Log( build, "there is a game already, version %s\n", *version.version ? version.version : "unknown" );
    }
    if ( Installed_Program( game, path ) && System_IsRunning( path ) ) {
        return Build_Fail( build, "The game in this folder is running. Please close the game first, and try again.\n%s", game );
    }
    if ( !build->order.overNewer && Installed_Compare( version.version, build->parts.version ) > 0 ) {
        return Build_Fail( build, "The game in this folder is newer (%s) than what this Setup builds (%s). Its save states and settings may be more than the older one can read. "
                           "Please load a newer Setup, or choose another folder.\n%s", version.version, build->parts.version, game );
    }
    snprintf( path, sizeof( path ), "%.4000s/%s", game, Installed_DiscName( build->release ) );
    if ( build->order.copyDisc && System_Look( path, &size ) != THERE_NOT && ( System_Look( path, NULL ) != THERE_FILE || size != build->discBytes ) ) {
        return Build_Fail( build, "The disc image would be copied to this file, but there is another one already, and it is not the right one. Please move it away, or let the game "
                           "read the image from where it lies.\n%s", path );
    }
    return 1;
}

/* ===== In an app ===== */

// Whether an earlier building of the same kit has unpacked everything.
static int IsUnpacked( build_t *build )
{
    char    path[PATH_MOST], text[32];
    file_t  *file;
    int     isSame;

    snprintf( path, sizeof( path ), "%s/" UNPACKED, build->order.work );
    file = System_Open( path, 0, 0 );
    isSame = file && System_Read( file, text, 32 ) == 32 && !memcmp( text, build->parts.kit, 32 );
    if ( file ) {
        System_Close( file );
    }
    return isSame;
}

static int SayUnpacked( build_t *build )
{
    char    path[PATH_MOST];
    file_t  *file;
    int     good;

    snprintf( path, sizeof( path ), "%s/" UNPACKED, build->order.work );
    file = System_Open( path, 1, 0 );
    good = file && System_Write( file, build->parts.kit, 32 );
    if ( file ) {
        good &= System_Close( file );
    }
    return good || Build_FailFile( build, WORD( "This cannot be written" ), path );
}

// The app's own programs, under the names that the steps have for them. Each time anew: after an update of the app they lie in another folder.
static int LinkPrograms( build_t *build )
{
    int i;

    for ( i = 0; i < build->parts.linkCount; i++ ) {
        char path[PATH_MOST], to[PATH_MOST], *end;

        snprintf( to, sizeof( to ), "%s/%s", build->order.programs, build->parts.linksTo[i] );
        if ( System_Look( to, NULL ) != THERE_FILE ) {
            return Build_FailDownload( build, "%s is missing", to );
        }
        snprintf( path, sizeof( path ), "%s/%s", build->order.work, build->parts.links[i] );
        end = strrchr( path, '/' );
        *end = 0;
        if ( !System_MakeFolders( path ) ) {
            return Build_FailFile( build, WORD( "This folder cannot be made" ), path );
        }
        *end = '/';
        if ( !System_RemoveFile( path ) || !System_MakeLink( path, to ) ) {
            return Build_FailFile( build, WORD( "This cannot be made" ), path );
        }
    }
    return 1;
}

static int CopyFile( build_t *build, const char *from, const char *to, int program, int counted );

// The new game gets its name when all of it is on the disk; until then there is only the older one, if any.
static int PlaceInApp( build_t *build )
{
    char    from[PATH_MOST], part[PATH_MOST], to[PATH_MOST];
    file_t  *file;
    int     good;

    snprintf( from, sizeof( from ), "%s/%s", build->order.work, build->parts.program );
    snprintf( part, sizeof( part ), "%s/new.part", build->order.game );
    snprintf( to, sizeof( to ), "%s/libgame-%.10s.so", build->order.game, build->parts.kit );
    if ( !CopyFile( build, from, part, 0, 0 ) ) {
        return 0;
    }
    file = System_Open( part, 0, 0 );
    good = file && System_Sync( file );
    if ( !good ) {
        Build_FailFile( build, WORD( "This cannot be written" ), part );
    }
    if ( file ) {
        System_Close( file );
    }
    return good && ( System_Move( part, to ) || Build_FailFile( build, WORD( "This cannot be written" ), to ) );
}

static int MakeWork( build_t *build )
{
    const char  *work = build->order.work, *game = build->order.game;
    char        path[PATH_MOST], message[1000];
    names_t     *names = calloc( 1, sizeof( *names ) );
    int         good;

    if ( !Build_FolderLooksRight( game, message, sizeof( message ) ) || !Build_FolderLooksRight( work, message, sizeof( message ) ) ) {
        free( names );
        return Fail( build, "one of the folders belongs to the system", message );
    }
    build->madeGame = System_Look( game, NULL ) == THERE_NOT;
    if ( !System_MakeFolders( game ) ) {
        free( names );
        return Build_FailFile( build, WORD( "This folder cannot be made" ), game );
    }
    if ( !System_MakeFolders( work ) ) {
        free( names );
        return Build_FailFile( build, WORD( "This folder cannot be made" ), work );
    }
    System_List( work, AddName, names );
    good = !names->count || Has( work, MARK );
    free( names );
    if ( !good ) {
        return Build_Fail( build, "There are other files in the folder where the game would be built. Please choose an empty one:\n%s", work );
    }
    snprintf( path, sizeof( path ), "%s/" MARK, work );
    build->claim = System_Claim( path );
    if ( !build->claim ) {
        return System_WhyKind() == WHY_DENIED || System_WhyKind() == WHY_FULL ? Build_FailFile( build, WORD( "This cannot be written" ), path )
                                                                              : Build_Fail( build, "Setup is building the game in this folder already:\n%s", work );
    }
    build->goesOn = Build_IsInApp( build ) && IsUnpacked( build );
    if ( !build->goesOn ) {
        EmptyWork( build, NULL );
    }
    snprintf( path, sizeof( path ), "%s/log.txt", work );
    build->log = System_Open( path, build->goesOn ? OPEN_MORE : 1, 0 );
    if ( !build->log ) {
        return Build_FailFile( build, WORD( "This cannot be written" ), path );
    }
    System_Lock( build->lock );
    snprintf( build->progress.log, sizeof( build->progress.log ), "%s", path );
    System_Unlock( build->lock );
    if ( !System_RemoveTree( build->old ) || !System_RemoveTree( build->fresh ) ) {
        return Build_FailFile( build, WORD( "This cannot be removed" ), build->fresh );
    }
    return System_MakeFolders( build->fresh ) || Build_FailFile( build, WORD( "This folder cannot be made" ), build->fresh );
}

static int CheckRoom( build_t *build )
{
    const char  *work = build->order.work, *game = build->order.game;
    int         inGame = !strncmp( work, game, strlen( game ) ), gameMB = build->parts.gameMB + ( build->order.copyDisc ? build->discBytes / MB : 0 );
    int         workMB = build->parts.diskMB + ( inGame ? gameMB : 0 ), letters = System_Letters( work ) + 1 + build->parts.longest - System_LongestPath();
    long long   free = System_FreeDisk( work ), freeGame = System_FreeDisk( game );

    Build_Log( build, "%lld MB free, %d wanted%s\n", free / MB, workMB, inGame ? "" : "; and where the game goes:" );
    if ( !inGame ) {
        Build_Log( build, "%lld MB free, %d wanted\n", freeGame / MB, gameMB );
    }
    if ( letters > 0 ) {
        return Build_Fail( build, "The path of this folder is %d letters too long for the programs that build the game. Please choose one with a shorter path:\n%s", letters, work );
    }
    if ( free >= 0 && free / MB < ( build->goesOn ? workMB / 2 : workMB ) && Build_IsInApp( build ) ) {
        return Build_Fail( build, "There is too little room on this device: building the game takes %d MB, and %lld MB are free. (Afterwards the game takes only %d MB.) "
                           "Please make some room, and try again.", workMB, free / MB, gameMB );
    }
    if ( free >= 0 && free / MB < workMB && !Build_IsInApp( build ) ) {
        return Build_Fail( build, "There is too little room on the disk: building the game takes %d MB, and %lld MB are free. (Afterwards the game takes only %d MB.) "
                           "Please make some room, or choose a folder on another disk.\n%s", workMB, free / MB, gameMB, work );
    }
    if ( !inGame && freeGame >= 0 && freeGame / MB < gameMB ) {
        return Build_Fail( build, "There is too little room on the disk: the game takes %d MB, and %lld MB are free.\n%s", gameMB, freeGame / MB, game );
    }
    return 1;
}

/* ===== Putting in place ===== */

static int CopyFile( build_t *build, const char *from, const char *to, int program, int counted )
{
    file_t  *in = System_Open( from, 0, 0 ), *out = in ? System_Open( to, 1, program ) : NULL;
    char    *bytes = malloc( PIECE );
    int     n = 0, good = in && out, done = 0;

    if ( !good ) {
        Build_FailFile( build, in ? WORD( "This cannot be written" ) : WORD( "This cannot be read" ), in ? to : from );
    }
    while ( good && !Build_IsStopped( build ) && ( n = System_Read( in, bytes, PIECE ) ) > 0 ) {
        good = System_Write( out, bytes, n ) || Build_FailFile( build, WORD( "This cannot be written" ), to );
        done += n;
        if ( counted ) {
            Build_Count( build, done / MB, counted );
        }
    }
    if ( good && n < 0 ) {
        good = Build_FailFile( build, WORD( "This cannot be read" ), from );
    }
    free( bytes );
    if ( in ) {
        System_Close( in );
    }
    if ( out && !System_Close( out ) && good ) {
        good = Build_FailFile( build, WORD( "This cannot be written" ), to );
    }
    return good && !Build_IsStopped( build );
}

// Where the disc image stays: a text beside the program, or on a Mac within the app, which goes with it wherever the player puts it.
static int WriteDiscFile( build_t *build )
{
    static const char   remark[] = "# The game reads your disc image from this place. If you move it, run Holmcross Setup once more, or write the new place here.\n";
    const char          *disc = build->order.disc, *game = build->order.game;
    char                path[PATH_MOST];
    const char          *inApp = strstr( build->parts.programTo, "MacOS/" );
    int                 length = strlen( game ), good;
    file_t              *file;

    if ( !disc || build->order.copyDisc || ( !strncmp( disc, game, length ) && disc[length] == '/' && !strchr( disc + length + 1, '/' ) ) ) {
        return 1;                                                           // the game finds one beside itself
    }
    snprintf( path, sizeof( path ), "%s/%.*s%s", build->fresh, inApp ? (int)( inApp - build->parts.programTo ) + 6 : 0, build->parts.programTo, inApp ? MAC_DISC_FILE : DISC_FILE );
    file = System_Open( path, 1, 0 );
    good = file && System_Write( file, remark, sizeof( remark ) - 1 ) && System_Write( file, disc, strlen( disc ) ) && System_Write( file, "\n", 1 );
    if ( file ) {
        good &= System_Close( file );
    }
    return good || Build_FailFile( build, WORD( "This cannot be written" ), path );
}

// The program goes to the rest of the new game, which has been unpacked already; and what the system wants done to it.
static int Finish( build_t *build )
{
    char    from[PATH_MOST], to[PATH_MOST], output[PATH_MOST];
    int     i, code = -1;

    snprintf( from, sizeof( from ), "%s/%s", build->order.work, build->parts.program );
    snprintf( to, sizeof( to ), "%s/%s", build->fresh, build->parts.programTo );
    if ( !CopyFile( build, from, to, 1, 0 ) || !WriteDiscFile( build ) ) {
        return 0;
    }
    snprintf( output, sizeof( output ), "%s/said-finish.txt", build->order.work );
    for ( i = 0; i < build->parts.finishCount; i++ ) {
        const char  *words[16], *none[] = { NULL };
        char        *p = build->parts.finishes[i];
        int         count = 0;
        process_t   *process;

        Build_Log( build, "%s\n", p );
        while ( p && count < 15 ) {
            words[count++] = p;
            p = strchr( p, '\t' );
            if ( p ) {
                *p++ = 0;
            }
        }
        words[count] = NULL;
        process = System_Start( words, build->fresh, none, output );
        if ( !process ) {
            return Build_FailFile( build, WORD( "This cannot be started" ), words[0] );
        }
        while ( !System_Ended( process, &code ) ) {
            if ( Build_IsStopped( build ) ) {
                System_End( process );
                return 0;
            }
            System_Wait( &process, 1, 100 );
        }
        Build_LogFile( build, output );
        if ( code ) {
            return Build_Fail( build, "The game was built, but the last thing to be done to it has failed (%s, %d). An older game is as it was.", words[0], code );
        }
    }
    return 1;
}

static int MoveIn( build_t *build, const char *from, const char *to, const char *name )
{
    char a[PATH_MOST], b[PATH_MOST];

    snprintf( a, sizeof( a ), "%s/%s", from, name );
    snprintf( b, sizeof( b ), "%s/%s", to, name );
    return System_Move( a, b );
}

// A folder with a game in it may have names of ours, which are replaced. In any other they are somebody's files. "names" gets what the new game has at its top.
static int CheckNames( build_t *build, names_t *names )
{
    version_t   version;
    int         i, isOurs;

    Installed_Version( build->order.game, &version );
    isOurs = version.isThere;

    names->count = 0;
    System_List( build->fresh, AddName, names );
    for ( i = 0; i < names->count && !isOurs; i++ ) {
        if ( Has( build->order.game, names->names[i] ) ) {
            return Build_Fail( build, "There are other files in the folder for the game, and one of them is called \"%s\", as one of the game's. Please choose an empty folder:\n%s",
                               names->names[i], build->order.game );
        }
    }
    return 1;
}

static int NameIn( const names_t *names, const char *name )
{
    int i;

    for ( i = 0; i < names->count && strcmp( names->names[i], name ); i++ ) {
    }
    return i < names->count;
}

// When all ends half way, the list is there already: by that the next Setup knows that what came behind it is ours.
static void PutFirst( names_t *names, const char *name )
{
    char    first[sizeof( names->names[0] )];
    int     i;

    for ( i = 0; i < names->count && strcmp( names->names[i], name ); i++ ) {
    }
    if ( i < names->count ) {
        memcpy( first, names->names[0], sizeof( first ) );
        memcpy( names->names[0], names->names[i], sizeof( first ) );
        memcpy( names->names[i], first, sizeof( first ) );
    }
}

static int Place( build_t *build )
{
    const char  *game = build->order.game;
    names_t     *names = calloc( 1, sizeof( *names ) );
    filelist_t  *list = Installed_ReadList( game, NULL, 0 );                // of the older one
    char        disc[PATH_MOST];
    const char  *name = NULL;
    long long   size = 0;
    int         i, good = 1, isOurs = 0;                                    // the disc image there

    if ( build->order.copyDisc ) {                                          // first what takes long
        name = Installed_DiscName( build->release );
        snprintf( disc, sizeof( disc ), "%s/%s", game, name );
        System_Look( disc, &size );
        snprintf( disc, sizeof( disc ), "%s/%s", build->fresh, name );
        isOurs = size != build->discBytes;
        good = !isOurs || CopyFile( build, build->order.disc, disc, 0, build->discBytes / MB );
    }
    if ( !isOurs && Installed_ListedDisc( list ) && ( !name || !strcmp( name, Installed_ListedDisc( list ) ) ) ) {     // the copy of an earlier Setup stays
        name = Installed_ListedDisc( list );
        snprintf( disc, sizeof( disc ), "%s/%s", game, name );
        isOurs = System_Look( disc, NULL ) == THERE_FILE;
    }
    if ( good && !Installed_WriteList( build->fresh, build->parts.version, isOurs ? name : NULL ) ) {
        good = Build_FailFile( build, WORD( "This cannot be written" ), build->fresh );
    }
    good = good && CheckNames( build, names ) && ( System_MakeFolders( build->old ) || Build_FailFile( build, WORD( "This folder cannot be made" ), build->old ) );
    if ( !good ) {
        Installed_FreeList( list );
        free( names );
        return 0;
    }
    PutFirst( names, LIST_FILE );
    for ( i = 0; good && i < names->count; i++ ) {
        int had = Has( game, names->names[i] );

        if ( had && !MoveIn( build, game, build->old, names->names[i] ) ) {
            good = Build_FailFile( build, WORD( "This older game cannot be replaced" ), game );
            break;                                                          // this one is still there
        }
        if ( !MoveIn( build, build->fresh, game, names->names[i] ) ) {
            good = Build_FailFile( build, WORD( "This folder cannot be written" ), game );
            i++;
            break;
        }
    }
    if ( !good ) {                                                          // everything as it was
        while ( --i >= 0 ) {
            char path[PATH_MOST];

            snprintf( path, sizeof( path ), "%s/%s", game, names->names[i] );
            if ( !Has( build->fresh, names->names[i] ) ) {
                System_RemoveTree( path );
            }
            if ( Has( build->old, names->names[i] ) && !MoveIn( build, build->old, game, names->names[i] ) ) {
                Build_Log( build, "%s: cannot be brought back (%s); it is in setup-old\n", names->names[i], System_Why() );
            }
        }
    }
    if ( good && build->order.disc && !NameIn( names, DISC_FILE ) ) {       // the older game's, which is of a place that counts no more
        snprintf( disc, sizeof( disc ), "%s/" DISC_FILE, game );
        System_RemoveTree( disc );
    }
    free( names );
    if ( good && list ) {
        Installed_CleanUp( list, game, build->old );
    }
    if ( good && build->order.copyDisc && Installed_ListedDisc( list ) && strcmp( Installed_ListedDisc( list ), Installed_DiscName( build->release ) ) ) {
        snprintf( disc, sizeof( disc ), "%s/%s", game, Installed_ListedDisc( list ) );      // the copy of another release: the game would go on playing that
        System_RemoveFile( disc );
    }
    if ( good ) {
        Installed_Remember( game );
    }
    Installed_FreeList( list );
    if ( good && !System_RemoveTree( build->old ) ) {
        Build_Log( build, "the older game cannot be removed (%s): it is running still. The next Setup does it.\n", System_Why() );
    }
    return good;
}

/* ===== The whole ===== */

static int RunAll( build_t *build )
{
    char    path[PATH_MOST], path2[PATH_MOST];
    char    message[1000];
    names_t *names;
    time_t  now = time( NULL );
    int     i, before = 0, whole = 0;

    SetStage( build, STAGE_CHECK );
    if ( !ReadParts( build ) ) {
        return 0;
    }
    if ( build->order.disc && !Build_DiscLooksRight( build->order.disc, message, sizeof( message ) ) ) {
        long long size = 0;

        System_Look( build->order.disc, &size );
        Build_Log( build, "%lld bytes\n", size );
        return Fail( build, "the disc image does not look right", message );
    }
    if ( build->order.disc ) {
        Build_LookAtDisc( build->order.disc, &build->release, &build->discBytes );
    }
    if ( !MakeWork( build ) ) {
        return 0;
    }
    strftime( path, sizeof( path ), "%Y-%m-%d %H:%M", localtime( &now ) );
    Build_Log( build, "Setup, %s, %s\n", path, System_Name() );
    Build_Log( build, "this is version %s%s\n", build->parts.version, build->goesOn ? "; it goes on where an earlier one was" : "" );
    if ( Build_IsInApp( build ) ? !LinkPrograms( build ) : !CheckGame( build ) ) {
        return 0;
    }
    if ( !CheckRoom( build ) || ( !build->goesOn && !CheckArchives( build ) ) ) {
        return 0;
    }
    if ( build->order.disc ) {
        SetStage( build, STAGE_DISC );
        if ( !CheckDisc( build ) ) {
            return 0;
        }
    }

    SetStage( build, STAGE_UNPACK );
    for ( i = 0; i < build->parts.archiveCount; i++ ) {
        whole += build->parts.sizes[i] / MB;
    }
    for ( i = 0; i < build->parts.archiveCount && !build->goesOn; i++ ) {
        snprintf( path, sizeof( path ), "%s/%s", build->order.download, build->parts.archives[i] );
        if ( !Unpack( build, path, build->order.work, build->fresh, before, whole ) ) {
            return 0;
        }
        before += build->parts.sizes[i] / MB;
    }

    if ( Build_IsInApp( build ) ) {
        if ( !SayUnpacked( build ) ) {
            return 0;
        }
    } else {
        names = calloc( 1, sizeof( *names ) );
        i = CheckNames( build, names );
        free( names );
        if ( !i ) {
            return 0;
        }
    }

    SetStage( build, STAGE_BUILD );
    snprintf( path, sizeof( path ), "%s/tmp", build->order.work );
    snprintf( path2, sizeof( path2 ), "%s/steps.txt", build->order.work );
    if ( !System_MakeFolders( path ) || !Steps_Run( build, path2, build->order.work, build->order.jobs, build->order.halves ) ) {
        return 0;
    }

    if ( build->order.disc ) {
        SetStage( build, STAGE_TEST );
        snprintf( path, sizeof( path ), "%s/%s", build->order.work, build->parts.program );
        snprintf( path2, sizeof( path2 ), "%s/pictures.txt", build->order.work );
        snprintf( message, sizeof( message ), "%.900s/%.90s", Build_IsInApp( build ) ? build->order.programs : "", build->parts.trial ? build->parts.trial : "" );
        if ( !Trial_Run( build, build->parts.trial ? message : NULL, path, build->order.work, build->order.disc, build->release == AMERICAN_RELEASE, path2 ) ) {
            return 0;
        }
    }
    SetStage( build, STAGE_PLACE );
    if ( Build_IsInApp( build ) ) {
        return PlaceInApp( build );
    }
    return Finish( build ) && Place( build );
}

static void Run( void *data )
{
    build_t     *build = data;
    int         good = RunAll( build );
    result_t    result = good ? BUILD_DONE : build->stop && !*build->progress.message ? BUILD_STOPPED : BUILD_FAILED;
    char        kept[PATH_MOST];

    Build_Log( build, "\n%s after %.1f s\n", good ? "DONE" : result == BUILD_STOPPED ? "STOPPED" : "FAILED", System_Now() - build->begun );
    if ( build->log ) {
        System_Close( build->log );
        build->log = NULL;
    }
    // What stays: after a failure the log, where it was; after a good end the log, beside the game; when the player has stopped it, nothing. In an app: build.h
    snprintf( kept, sizeof( kept ), "%s/setup-log.txt", build->order.game );
    if ( build->claim ) {
        System_RemoveTree( build->fresh );
        if ( !build->order.keep ) {
            char path[PATH_MOST];

            snprintf( path, sizeof( path ), "%s/log.txt", build->order.work );
            if ( ( good || ( Build_IsInApp( build ) && result == BUILD_FAILED ) ) && System_Move( path, kept ) ) {
                System_Lock( build->lock );
                strcpy( build->progress.log, kept );
                System_Unlock( build->lock );
            }
            if ( !Build_IsInApp( build ) || result != BUILD_STOPPED ) {
                EmptyWork( build, result == BUILD_FAILED ? "log.txt" : NULL );
            }
        }
        System_Close( build->claim );
        if ( !build->order.keep && result != ( Build_IsInApp( build ) ? BUILD_STOPPED : BUILD_FAILED ) ) {
            System_RemoveTree( build->order.work );
        }
    }
    if ( result == BUILD_STOPPED && build->madeGame && !Build_IsInApp( build ) ) {
        System_RemoveFolder( build->order.game );
    }
    System_Lock( build->lock );
    build->progress.result = result;
    if ( result == BUILD_STOPPED && !build->order.keep ) {
        *build->progress.log = 0;
    }
    build->progress.seconds = System_Now() - build->begun;
    System_Unlock( build->lock );
}

const char *Build_StageName( stage_t stage )
{
    static const char *const names[] = {
        WORD( "Checking the download" ), WORD( "Checking the disc image" ), WORD( "Unpacking" ), WORD( "Building the game" ), WORD( "Trying out the game" ),
        WORD( "Putting the game in its place" )
    };

    return names[stage];
}

build_t *Build_Start( const order_t *order )
{
    build_t *build = calloc( 1, sizeof( *build ) );
    int     i;

    build->order = *order;
    System_Whole( order->download, build->paths[0] );
    System_Whole( order->game, build->paths[1] );
    if ( order->work ) {
        System_Whole( order->work, build->paths[2] );
    }
    if ( order->disc ) {
        Build_FindDisc( order->disc, build->paths[3] );
    }
    for ( i = 0; i < 4; i++ ) {                                             // without a stroke behind them
        int length = strlen( build->paths[i] );

        while ( length > 1 && build->paths[i][length - 1] == '/' ) {
            build->paths[i][--length] = 0;
        }
    }
    if ( !order->work ) {
        snprintf( build->paths[2], PATH_MOST, "%.4000s/setup-work", build->paths[1] );
    }
    build->order.download = build->paths[0];
    build->order.game = build->paths[1];
    build->order.work = build->paths[2];
    build->order.disc = order->disc ? build->paths[3] : NULL;
    build->order.copyDisc = order->disc && order->copyDisc;
    snprintf( build->fresh, PATH_MOST, "%.4000s/setup-new", build->order.game );
    snprintf( build->old, PATH_MOST, "%.4000s/setup-old", build->order.game );
    build->lock = System_MakeLock();
    build->begun = System_Now();
    build->thread = System_StartThread( Run, build );
    return build;
}

void Build_Look( build_t *build, progress_t *to )
{
    System_Lock( build->lock );
    *to = build->progress;
    System_Unlock( build->lock );
    if ( to->result == BUILD_RUNS ) {
        to->seconds = System_Now() - build->begun;
    }
}

void Build_Stop( build_t *build )
{
    build->stop = 1;
}

void Build_Close( build_t *build )
{
    System_JoinThread( build->thread );
    System_FreeLock( build->lock );
    free( build->parts.text );
    free( build );
}
