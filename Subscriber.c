#include <stdio.h>

int a; 
int n; 
typedef struct SRecord
{

    char phoneNum[11]; 
    int balance;
    char name[n]; 
    char address[a]; 


};
typedef struct SBlock
{
    int blockNum;
    int recordCount;
    SRecord records[BLOCK_SIZE]; 
    int nextBlock;
} SBlock;
typedef struct hdr
{
    long header;
    int totalRecords;
    int totalBlocks;
    int blockSize;
    long freepos;
    long freeBlock
} hdr;
typedef struct LO_nVS
{
    FILE *fp;
    hdr header;
};
 LOVns ;


 


