#include "graph.h"
#include "mpi.h"

// Enables/Disables the log messages from the master process
#define DEBUG_MASTER 1

// Probability that a cataclysm may occur [0-100] :(
#define PROB_CATACLYSM 100

// Number of iterations between two possible cataclysms
#define ITER_CATACLYSM 5



/**
 * Main routine executed by the master process.
 *
 * @param window SDL window pointer.
 * @param renderer SDL renderer pointer.
 * @param worldWidth Width of the world (in number of cells).
 * @param worldHeight Height of the world (in number of cells).
 * @param totalIterations Total number of iterations to simulate.
 * @param autoMode 1 for continuous execution, 0 for step-by-step execution.
 * @param distModeStatic 1 for static distribution, 0 for dynamic distribution.
 * @param grainSize Number of rows per block in dynamic distribution.
 * @param outputFile Path to save the final BMP image.
 * @param size Total number of MPI processes.
 */
void master (SDL_Window* window, SDL_Renderer* renderer, int worldWidth, int worldHeight, int totalIterations, int autoMode, int distModeStatic, int grainSize, char* outputFile, int size);

