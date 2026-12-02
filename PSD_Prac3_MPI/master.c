#include "master.h"

void master (SDL_Window* window, SDL_Renderer* renderer, int worldWidth, int worldHeight, int totalIterations, int autoMode, int distModeStatic, int grainSize, char* outputFile, int size){

    int numWorkers = size - 1;
    int screenWidth = worldWidth * CELL_SIZE;
    int screenHeight = worldHeight * CELL_SIZE;
    int isquit = 0;
    SDL_Event event;

    // Allocate both worlds in master
    unsigned short *worldA = (unsigned short*) malloc (worldWidth * worldHeight * sizeof(unsigned short));
    unsigned short *worldB = (unsigned short*) malloc (worldWidth * worldHeight * sizeof(unsigned short));

    clearWorld(worldA, worldWidth, worldHeight);
    clearWorld(worldB, worldWidth, worldHeight);

    // Initialize iteration 0 randomly in worldA
    initRandomWorld(worldA, worldWidth, worldHeight);

    // Draw iteration 0
    SDL_SetRenderDrawColor(renderer, 0x00, 0x00, 0x00, 0x00);
    SDL_RenderClear(renderer);
    drawWorld(worldB, worldA, renderer, 0, worldHeight - 1, worldWidth, worldHeight);
    SDL_RenderPresent(renderer);
    SDL_UpdateWindowSurface(window);

    if (SDL_PollEvent(&event) && event.type == SDL_QUIT)
        isquit = 1;

    if (!autoMode && !isquit){
        printf("World created (iteration 0). Press Enter to continue...\n");
        fflush(stdout);
        getchar();
    }

    unsigned short *currentWorld = worldA;
    unsigned short *newWorld = worldB;

    // Arrays to track assigned rows per worker
    int *workerStartRow = (int*) malloc (size * sizeof(int));
    int *workerNumRows = (int*) malloc (size * sizeof(int));

    for (int iteration = 1; iteration <= totalIterations && !isquit; iteration++){

        if (DEBUG_MASTER)
            printf("[Master] Starting iteration %d...\n", iteration);

        if (distModeStatic){
            // Equitable static distribution among the (size - 1) workers
            int baseRows = worldHeight / numWorkers;
            int remainder = worldHeight % numWorkers;
            int currentRow = 0;

            // Send work slices to each worker
            for (int w = 1; w <= numWorkers; w++){
                int rows = baseRows + (w <= remainder ? 1 : 0);
                workerStartRow[w] = currentRow;
                workerNumRows[w] = rows;

                if (rows > 0){
                    int startRow = currentRow;
                    int endRow = startRow + rows - 1;
                    int topRow = (startRow - 1 + worldHeight) % worldHeight;
                    int bottomRow = (endRow + 1) % worldHeight;

                    // Send control count, top ghost row, assigned area, and bottom ghost row
                    MPI_Send(&rows, 1, MPI_INT, w, TAG_CONTROL, MPI_COMM_WORLD);
                    MPI_Send(currentWorld + (topRow * worldWidth), worldWidth, MPI_UNSIGNED_SHORT,
                             w, TAG_TOP, MPI_COMM_WORLD);
                    MPI_Send(currentWorld + (startRow * worldWidth), rows * worldWidth, MPI_UNSIGNED_SHORT,
                             w, TAG_AREA, MPI_COMM_WORLD);
                    MPI_Send(currentWorld + (bottomRow * worldWidth), worldWidth, MPI_UNSIGNED_SHORT,
                             w, TAG_BOTTOM, MPI_COMM_WORLD);

                    currentRow += rows;
                }
            }

            int active = numWorkers;
            MPI_Status status;
            while (active) {
                MPI_Probe(MPI_ANY_SOURCE, TAG_RESULT, MPI_COMM_WORLD, &status);
                int sender = status.MPI_SOURCE;

                MPI_Recv(newWorld + (workerStartRow[sender] * worldWidth),
                             workerNumRows[sender] * worldWidth, MPI_UNSIGNED_SHORT,
                             sender, TAG_RESULT, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

                --active;
            }
        }
        else{
            // Dynamic distribution with grainSize
            int nextRow = 0;
            int activeWorkers = 0;
            MPI_Status status;

            // Send initial grain to each available worker
            for (int w = 1; w <= numWorkers && nextRow < worldHeight; w++){
                int rows = (worldHeight - nextRow < grainSize) ? (worldHeight - nextRow) : grainSize;
                int startRow = nextRow;
                int endRow = startRow + rows - 1;
                int topRow = (startRow - 1 + worldHeight) % worldHeight;
                int bottomRow = (endRow + 1) % worldHeight;

                workerStartRow[w] = startRow;
                workerNumRows[w] = rows;

                MPI_Send(&rows, 1, MPI_INT, w, TAG_CONTROL, MPI_COMM_WORLD);
                MPI_Send(currentWorld + (topRow * worldWidth), worldWidth, MPI_UNSIGNED_SHORT,
                         w, TAG_TOP, MPI_COMM_WORLD);
                MPI_Send(currentWorld + (startRow * worldWidth), rows * worldWidth, MPI_UNSIGNED_SHORT,
                         w, TAG_AREA, MPI_COMM_WORLD);
                MPI_Send(currentWorld + (bottomRow * worldWidth), worldWidth, MPI_UNSIGNED_SHORT,
                         w, TAG_BOTTOM, MPI_COMM_WORLD);

                nextRow += rows;
                activeWorkers++;
            }

            // Receive finished grains from any worker and dispatch remaining rows
            while (activeWorkers > 0){
                MPI_Probe(MPI_ANY_SOURCE, TAG_RESULT, MPI_COMM_WORLD, &status);
                int sender = status.MPI_SOURCE;

                MPI_Recv(newWorld + (workerStartRow[sender] * worldWidth),
                         workerNumRows[sender] * worldWidth, MPI_UNSIGNED_SHORT,
                         sender, TAG_RESULT, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                activeWorkers--;

                if (nextRow < worldHeight){
                    int rows = (worldHeight - nextRow < grainSize) ? (worldHeight - nextRow) : grainSize;
                    int startRow = nextRow;
                    int endRow = startRow + rows - 1;
                    int topRow = (startRow - 1 + worldHeight) % worldHeight;
                    int bottomRow = (endRow + 1) % worldHeight;

                    workerStartRow[sender] = startRow;
                    workerNumRows[sender] = rows;

                    MPI_Send(&rows, 1, MPI_INT, sender, TAG_CONTROL, MPI_COMM_WORLD);
                    MPI_Send(currentWorld + (topRow * worldWidth), worldWidth, MPI_UNSIGNED_SHORT,
                             sender, TAG_TOP, MPI_COMM_WORLD);
                    MPI_Send(currentWorld + (startRow * worldWidth), rows * worldWidth, MPI_UNSIGNED_SHORT,
                             sender, TAG_AREA, MPI_COMM_WORLD);
                    MPI_Send(currentWorld + (bottomRow * worldWidth), worldWidth, MPI_UNSIGNED_SHORT,
                             sender, TAG_BOTTOM, MPI_COMM_WORLD);

                    nextRow += rows;
                    activeWorkers++;
                }
            }
        }

        // Cataclysm check every ITER_CATACLYSM iterations
        if ((iteration % ITER_CATACLYSM == 0) && ((rand() % 100) < PROB_CATACLYSM)){
            int centerRow = worldHeight / 2;
            int centerCol = worldWidth / 2;
            tCoordinate cell;

            // Clear central row
            cell.row = centerRow;
            for (int col = 0; col < worldWidth; col++){
                cell.col = col;
                setCellAt(&cell, currentWorld, worldWidth, CELL_CATACLYSM);
                setCellAt(&cell, newWorld, worldWidth, CELL_EMPTY);
            }

            // Clear central column
            cell.col = centerCol;
            for (int row = 0; row < worldHeight; row++){
                cell.row = row;
                setCellAt(&cell, currentWorld, worldWidth, CELL_CATACLYSM);
                setCellAt(&cell, newWorld, worldWidth, CELL_EMPTY);
            }
        }

        // Render current iteration
        SDL_SetRenderDrawColor(renderer, 0x00, 0x00, 0x00, 0x00);
        SDL_RenderClear(renderer);
        drawWorld(currentWorld, newWorld, renderer, 0, worldHeight - 1, worldWidth, worldHeight);
        SDL_RenderPresent(renderer);
        SDL_UpdateWindowSurface(window);

        // Swap worlds for next iteration
        unsigned short *temp = currentWorld;
        currentWorld = newWorld;
        newWorld = temp;

        // Check SDL window close event
        if (SDL_PollEvent(&event) && event.type == SDL_QUIT)
            isquit = 1;

        if (!autoMode && !isquit){
            printf("Iteration %d finished. Press Enter to continue...\n", iteration);
            fflush(stdout);
            getchar();
        }
    }

    // Notify all workers to terminate
    int endSignal = END_PROCESSING;
    for (int w = 1; w <= numWorkers; w++){
        MPI_Send(&endSignal, 1, MPI_INT, w, TAG_CONTROL, MPI_COMM_WORLD);
    }

    // Save final board image
    if (outputFile != NULL){
        SDL_SetRenderDrawColor(renderer, 0x00, 0x00, 0x00, 0x00);
        SDL_RenderClear(renderer);
        drawWorld(newWorld, currentWorld, renderer, 0, worldHeight - 1, worldWidth, worldHeight);
        saveImage(renderer, outputFile, screenWidth, screenHeight);
    }

    // Cleanup SDL and memory
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    free(workerStartRow);
    free(workerNumRows);
    free(worldA);
    free(worldB);
}