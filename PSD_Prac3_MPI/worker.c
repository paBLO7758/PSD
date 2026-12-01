#include "worker.h"

void worker (int rank, int worldWidth, int worldHeight){

    int numRows;
    int maxLocalRows = worldHeight + 2;

    // Allocate local buffers once (including 2 ghost rows: top and bottom)
    unsigned short *localCurrent = (unsigned short*) malloc (maxLocalRows * worldWidth * sizeof(unsigned short));
    unsigned short *localNew = (unsigned short*) malloc (maxLocalRows * worldWidth * sizeof(unsigned short));

    clearWorld(localCurrent, worldWidth, maxLocalRows);
    clearWorld(localNew, worldWidth, maxLocalRows);

    if (DEBUG_WORKER)
        printf("[Worker %d] Ready and waiting for work...\n", rank);

    while (1){
        // 1. Receive number of rows to process (or END_PROCESSING signal)
        MPI_Recv(&numRows, 1, MPI_INT, MASTER, TAG_CONTROL, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        if (numRows == END_PROCESSING){
            if (DEBUG_WORKER)
                printf("[Worker %d] END_PROCESSING received. Finishing...\n", rank);
            break;
        }

        if (DEBUG_WORKER)
            printf("[Worker %d] Receiving %d rows...\n", rank, numRows);

        // 2. Receive top ghost row -> row 0 of localCurrent
        MPI_Recv(localCurrent, worldWidth, MPI_UNSIGNED_SHORT, MASTER, TAG_TOP, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        // 3. Receive assigned area -> rows 1..numRows of localCurrent
        MPI_Recv(localCurrent + worldWidth, numRows * worldWidth, MPI_UNSIGNED_SHORT, MASTER, TAG_AREA, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        // 4. Receive bottom ghost row -> row (numRows + 1) of localCurrent
        MPI_Recv(localCurrent + (numRows + 1) * worldWidth, worldWidth, MPI_UNSIGNED_SHORT, MASTER, TAG_BOTTOM, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        // 5. Compute next state for rows 1..numRows
        updateWorld(localCurrent, localNew, 1, numRows, worldWidth);

        // 6. Send computed area back to master (skipping top ghost row)
        MPI_Send(localNew + worldWidth, numRows * worldWidth, MPI_UNSIGNED_SHORT, MASTER, TAG_RESULT, MPI_COMM_WORLD);
    }

    free(localCurrent);
    free(localNew);
}