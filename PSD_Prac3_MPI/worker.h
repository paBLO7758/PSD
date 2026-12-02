#include "mpi.h"
#include "world.h"

// Enables/Disables the log messages from worker processes
#define DEBUG_WORKER 0


/**
 * Main routine executed by the worker process.
 *
 * @param rank Rank (1...n - 1) of the worker process
 * @param worldWidth Height of the world (in number of cells).
 * @param worldHeight Width of the world (in number of cells).
 */
void worker (int rank, int worldWidth, int worldHeight);
