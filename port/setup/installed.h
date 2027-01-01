// installed.h -- the game that is in a folder already: which version, what of the folder is ours, and to remove that
//
// The building writes a list into the game's folder (LIST_FILE) with every file that it has put there and its checksum. Only by that list is anything ever removed: a file
// goes when it is the one in the list, to the letter; what has changed, what is not in it, and whatever is reached through a link, stays. A list that is not whole is not used.
#ifndef SETUP_INSTALLED_H
#define SETUP_INSTALLED_H

#include "system.h"

#define LIST_FILE       "setup-files.txt"

const char  *Installed_DiscName( int release );                             // what a copy of the disc image is called: "Wild Arms (USA).bin", "Wild Arms (SCES-01174).bin"

typedef struct {
    int     isThere;                                                        // a game of ours: its program, or a good list
    char    version[32];                                                    // "0.1.0"; empty: it does not say
} version_t;

void        Installed_Version( const char *game, version_t *to );
int         Installed_IsWhole( const char *game, const char *version );     // the game of that version, and each of its files is as Setup has put it there
int         Installed_NotedDisc( const char *game, char *to );              // where that game was told that the disc image lies; to: PATH_MOST. 0: it was not
int         Installed_Compare( const char *version, const char *other );    // less than 0: the first is older. One that is empty is older than any other
int         Installed_Program( const char *game, char *path );              // the game's program, when there is one; path: PATH_MOST

/* ===== The list ===== */

typedef struct list_of_files filelist_t;

// For the files in a folder that is to become the game, and the disc image that Setup has copied there, or NULL. 0: it cannot be written
int         Installed_WriteList( const char *folder, const char *version, const char *discCopy );
filelist_t  *Installed_ReadList( const char *game, char *why, int size );   // NULL: there is none, or it is damaged, and "why" says it for the player
void        Installed_FreeList( filelist_t *list );
const char  *Installed_ListedDisc( const filelist_t *list );                // the name of the disc image in the folder that is Setup's copy, or NULL
// After a newer game has taken the place of the one with that list: what the newer one does not have any more goes, and what somebody had put into the older one's
// folders comes back to them from "old".
void        Installed_CleanUp( const filelist_t *list, const char *game, const char *old );

/* ===== Removing ===== */

typedef struct {
    char        version[32];
    int         files;                                                      // that go
    long long   bytes;
    int         hasDiscCopy;                                                // one that Setup has made, which goes only when the player says so
    int         others;                                                     // files and folders that stay, and the names of the first
    char        otherNames[300];
    char        entry[200];                                                 // "The entry in the start menu"; empty: there is none
} plan_t;

int         Installed_Plan( const char *game, plan_t *to, char *why, int size );                // 0: it cannot be removed, and "why" says it for the player
// 1: all of the plan is gone, and the folder too unless something else is in it (isFolderLeft).
int         Installed_Remove( const char *game, int withDisc, int *isFolderLeft, char *why, int size );

/* ===== Where the last one went ===== */

void        Installed_Remember( const char *game );                         // in the folder with the player's saves
int         Installed_Remembered( char *to );                               // a game that is still there; to: PATH_MOST
void        Installed_Forget( const char *game );
int         Installed_LastLine( const char *file, char *to );               // of a text of ours with a path in it, after remarks

#endif
