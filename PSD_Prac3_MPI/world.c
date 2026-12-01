#include "world.h"


void getCellUp (tCoordinate* c, tCoordinate* destCell){
    destCell->row = c->row-1;
    destCell->col = c->col;
}

void getCellDown (tCoordinate* c, tCoordinate* destCell){
    destCell->row = c->row+1;
    destCell->col = c->col;
}

void getCellLeft (tCoordinate* c, int worldWidth, tCoordinate* destCell){
    destCell->row = c->row;
    destCell->col = c->col >0 ? c->col-1 : worldWidth-1;
	
}

void getCellRight (tCoordinate* c, int worldWidth, tCoordinate* destCell){
    destCell->row = c->row;
    destCell->col = c->col < worldWidth-1 ? c->col+1 : 0;
}


unsigned short int getCellAtWorld (tCoordinate* c, 
			   unsigned short* world,
			   int worldWidth){
				   
	return (world[(c->row*worldWidth)+c->col]);	
}

void setCellAt (tCoordinate* c, 
			   unsigned short* world,
			   int worldWidth,
			   unsigned short int type){
	
	world[(c->row*worldWidth)+c->col] = type;	
}

void initRandomWorld (unsigned short *w, 
					int worldWidth, 
					int worldHeight){

	tCoordinate cell;
	
		for (int col=0; col<worldWidth; col++)
			for (int row=0; row<worldHeight; row++)
				if ((rand()%100)<INITIAL_CELLS_PERCENTAGE){					
					cell.row = row;
					cell.col = col;	
					setCellAt (&cell, w, worldWidth, CELL_LIVE);	
				}
}

void clearWorld (unsigned short *w, 
				int worldWidth, 
				int worldHeight){
	
	tCoordinate cell;

		for (int col=0; col<worldWidth; col++)
			for (int row=0; row<worldHeight; row++){
				cell.row = row;
				cell.col = col;
				setCellAt (&cell, w, worldWidth, CELL_EMPTY);				
			}
}

void calculateLonelyCell (){
	
	//int value, total=0; 
	tMatrix matrixA = (tMatrix) malloc (MATRIX_SIZE*MATRIX_SIZE*sizeof(int));
	tMatrix matrixB = (tMatrix) malloc (MATRIX_SIZE*MATRIX_SIZE*sizeof(int));
	tMatrix matrixC = (tMatrix) malloc (MATRIX_SIZE*MATRIX_SIZE*sizeof(int));	
	
		// Random matrix A
		for (int i=0; i<(MATRIX_SIZE*MATRIX_SIZE); i++)
			matrixA[i] = (rand() % 1000);
		
		// Random matrix B
		for (int i=0; i<(MATRIX_SIZE*MATRIX_SIZE); i++)
			matrixB[i] = (rand() % 1000);
	
		for (int i=0; i<MATRIX_SIZE; i++)
			for (int j=0; j<MATRIX_SIZE; j++){
				matrixC[(i*MATRIX_SIZE)+j]=0;
				for (int k=0; k<MATRIX_SIZE; k++)
					matrixC[(i*MATRIX_SIZE)+j] += matrixA[(i*MATRIX_SIZE)+k]*matrixB[(k*MATRIX_SIZE)+j];
			}
	
	free (matrixA);
	free (matrixB);
	free (matrixC);
}


//------------------------NOVEDADES------------------------


void updateCell (tCoordinate *cell, unsigned short* currentWorld, unsigned short* newWorld, int worldWidth){

    int neighbours = 0;
    tCoordinate neighbor, aux;

    // Check up
    getCellUp(cell, &neighbor);
    if (getCellAtWorld(&neighbor, currentWorld, worldWidth) == CELL_LIVE)
        neighbours++;

    // Check down
    getCellDown(cell, &neighbor);
    if (getCellAtWorld(&neighbor, currentWorld, worldWidth) == CELL_LIVE)
        neighbours++;

    // Check left
    getCellLeft(cell, worldWidth, &neighbor);
    if (getCellAtWorld(&neighbor, currentWorld, worldWidth) == CELL_LIVE)
        neighbours++;

    // Check right
    getCellRight(cell, worldWidth, &neighbor);
    if (getCellAtWorld(&neighbor, currentWorld, worldWidth) == CELL_LIVE)
        neighbours++;

    // Check up-left
    getCellLeft(cell, worldWidth, &aux);
    getCellUp(&aux, &neighbor);
    if (getCellAtWorld(&neighbor, currentWorld, worldWidth) == CELL_LIVE)
        neighbours++;

    // Check up-right
    getCellRight(cell, worldWidth, &aux);
    getCellUp(&aux, &neighbor);
    if (getCellAtWorld(&neighbor, currentWorld, worldWidth) == CELL_LIVE)
        neighbours++;

    // Check down-left
    getCellLeft(cell, worldWidth, &aux);
    getCellDown(&aux, &neighbor);
    if (getCellAtWorld(&neighbor, currentWorld, worldWidth) == CELL_LIVE)
        neighbours++;

    // Check down-right
    getCellRight(cell, worldWidth, &aux);
    getCellDown(&aux, &neighbor);
    if (getCellAtWorld(&neighbor, currentWorld, worldWidth) == CELL_LIVE)
        neighbours++;

    unsigned short currentState = getCellAtWorld(cell, currentWorld, worldWidth);

    // Lonely cell: empty cell with 0 live neighbours
    if (currentState == CELL_EMPTY && (neighbours == 0))
        calculateLonelyCell();

    // Cell remains alive
    if (currentState == CELL_LIVE && ((neighbours == 2) || (neighbours == 3)))
        setCellAt(cell, newWorld, worldWidth, CELL_LIVE);

    // New cell is born
    else if (currentState == CELL_EMPTY && (neighbours == 3))
        setCellAt(cell, newWorld, worldWidth, CELL_LIVE);

    // Cell dies or stays empty
    else
        setCellAt(cell, newWorld, worldWidth, CELL_EMPTY);
}

void updateWorld (unsigned short *currentWorld, unsigned short *newWorld, int firstRow, int lastRow, int worldWidth){

    tCoordinate cell;

    for (int row = firstRow; row <= lastRow; row++){
        for (int col = 0; col < worldWidth; col++){
            cell.row = row;
            cell.col = col;
            updateCell(&cell, currentWorld, newWorld, worldWidth);
        }
    }
}


