#include "worker.h"

void worker (int rank, int worldWidth, int worldHeight){

    int numRows;
    int maxLocalRows = worldHeight + 2;

    // asignamos memoria para mundo actual y mundo nuevo (locales del worker)
    unsigned short *localCurrent = (unsigned short*) malloc (maxLocalRows * worldWidth * sizeof(unsigned short));
    unsigned short *localNew = (unsigned short*) malloc (maxLocalRows * worldWidth * sizeof(unsigned short));

    clearWorld(localCurrent, worldWidth, maxLocalRows);
    clearWorld(localNew, worldWidth, maxLocalRows);

    if (DEBUG_WORKER)
        printf("[Worker %d] Ready and waiting for work...\n", rank);

    while (1){
        // recibimos numero de rows o señal de fin
        MPI_Recv(&numRows, 1, MPI_INT, MASTER, TAG_CONTROL, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        if (numRows == END_PROCESSING){
            if (DEBUG_WORKER)
                printf("[Worker %d] END_PROCESSING received. Finishing...\n", rank);
            break;
        }

        if (DEBUG_WORKER)
            printf("[Worker %d] Receiving %d rows...\n", rank, numRows);

        // recibimos top ghost row
        MPI_Recv(localCurrent, worldWidth, MPI_UNSIGNED_SHORT, MASTER, TAG_TOP, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        // recibimos region del worker
        MPI_Recv(localCurrent + worldWidth, numRows * worldWidth, MPI_UNSIGNED_SHORT, MASTER, TAG_AREA, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        // recibimos bottom ghost row
        MPI_Recv(localCurrent + (numRows + 1) * worldWidth, worldWidth, MPI_UNSIGNED_SHORT, MASTER, TAG_BOTTOM, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        // computar estado nuevo
        updateWorld(localCurrent, localNew, 1, numRows, worldWidth);

        // enviamos el resultado al master quitando el top ghost row
        MPI_Send(localNew + worldWidth, numRows * worldWidth, MPI_UNSIGNED_SHORT, MASTER, TAG_RESULT, MPI_COMM_WORLD);
    }

    free(localCurrent);
    free(localNew);
}