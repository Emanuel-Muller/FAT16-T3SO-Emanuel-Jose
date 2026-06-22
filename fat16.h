#ifndef FAT16_H
#define FAT16_H

#include <stdint.h>
#include <stdio.h>

#pragma pack(push,1)

typedef struct
{
    uint8_t jump[3];
    char oem[8];

    uint16_t bytesPerSector;
    uint8_t sectorsPerCluster;

    uint16_t reservedSectors;
    uint8_t fatCount;

    uint16_t rootEntries;

    uint16_t totalSectors16;

    uint8_t media;

    uint16_t sectorsPerFat;

    uint16_t sectorsPerTrack;
    uint16_t heads;

    uint32_t hiddenSectors;
    uint32_t totalSectors32;

} BootSector;

typedef struct
{
    char name[8];
    char ext[3];

    uint8_t attr;

    uint8_t reserved[10];

    uint16_t time;
    uint16_t date;

    uint16_t firstCluster;

    uint32_t fileSize;

} DirectoryEntry;

#pragma pack(pop)

typedef struct
{
    FILE *image;

    BootSector boot;

    uint32_t fatOffset;
    uint32_t rootOffset;
    uint32_t dataOffset;

} FAT16;

int fat16_open(FAT16 *fat,const char *imagePath);
void fat16_close(FAT16 *fat);

void fat16_printInfo(FAT16 *fat);

void fat16_listFiles(FAT16 *fat);

DirectoryEntry* fat16_findFile(
    FAT16 *fat,
    const char *filename
);

void fat16_showAttributes(
    DirectoryEntry *entry
);

void fat16_showContent(
    FAT16 *fat,
    DirectoryEntry *entry
);
int fat16_renameFile(
    FAT16 *fat, 
    const char *antigo, 
    const char *novo
);
int fat16_deleteFile(
    FAT16 *fat,
    const char *filename
);

void fat16_setFatEntry(
    FAT16 *fat,
    uint16_t cluster,
    uint16_t value
);
uint16_t fat16_findFreeCluster(
    FAT16 *fat
);

long fat16_findFreeDirectoryEntry(
    FAT16 *fat
);

int fat16_insertFile(
    FAT16 *fat,
    const char *hostFile
);
#endif