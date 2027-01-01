// launcher.h -- Setup for a launcher of many games, which has its own window and shows none of ours (recomplauncher.json; port/README.md, "For a launcher")
#ifndef SETUP_LAUNCHER_H
#define SETUP_LAUNCHER_H

#include "build.h"

// Builds the game unless it is there already, and says on lines of its own how far it is, or what is wrong with the disc image. What main ends with.
int     Launcher_Prepare( const order_t *order, build_t *volatile *building );
// Starts the game that is in that folder, with the disc image, or NULL for the one that it was told when it was built, and these options for the game; "count" of them.
// What main ends with, or -1: no game is there.
int     Launcher_Play( const char *game, const char *disc, char **options, int count );

#endif
