#include "fat16.h"

#include <stdlib.h>
#include <string.h>

static uint32_t clusterToOffset(
    FAT16 *fat,
    uint16_t cluster)
{
    return fat->dataOffset +
           (cluster - 2) *
           fat->boot.sectorsPerCluster *
           fat->boot.bytesPerSector;
}

int fat16_open(
    FAT16 *fat,
    const char *imagePath)
{
    fat->image = fopen(imagePath,"rb+");

    if(!fat->image)
        return 0;

    fread(
        &fat->boot,
        sizeof(BootSector),
        1,
        fat->image);

    fat->fatOffset =
        fat->boot.reservedSectors *
        fat->boot.bytesPerSector;

    fat->rootOffset =
        fat->fatOffset +
        fat->boot.fatCount *
        fat->boot.sectorsPerFat *
        fat->boot.bytesPerSector;

    fat->dataOffset =
        fat->rootOffset +
        fat->boot.rootEntries *
        sizeof(DirectoryEntry);

    return 1;
}

void fat16_close(FAT16 *fat)
{
    if(fat->image)
        fclose(fat->image);
}

void fat16_printInfo(FAT16 *fat)
{
    printf("Bytes/sector: %u\n",
           fat->boot.bytesPerSector);

    printf("Sectors/cluster: %u\n",
           fat->boot.sectorsPerCluster);

    printf("Root entries: %u\n",
           fat->boot.rootEntries);

    printf("Sectors/FAT: %u\n",
           fat->boot.sectorsPerFat);
}

static void formatName(
    DirectoryEntry *e,
    char *out)
{
    char name[9];
    char ext[4];

    memcpy(name,e->name,8);
    memcpy(ext,e->ext,3);

    name[8]='\0';
    ext[3]='\0';

    for(int i=7;i>=0;i--)
    {
        if(name[i]==' ')
            name[i]='\0';
        else
            break;
    }

    for(int i=2;i>=0;i--)
    {
        if(ext[i]==' ')
            ext[i]='\0';
        else
            break;
    }

    if(strlen(ext))
        sprintf(out,"%s.%s",name,ext);
    else
        sprintf(out,"%s",name);
}

void fat16_listFiles(FAT16 *fat)
{
    DirectoryEntry entry;

    fseek(
        fat->image,
        fat->rootOffset,
        SEEK_SET);

    printf("\nArquivos:\n\n");

    for(int i=0;
        i<fat->boot.rootEntries;
        i++)
    {
        fread(
            &entry,
            sizeof(entry),
            1,
            fat->image);

        if(entry.name[0]==0x00)
            break;

        if((unsigned char)entry.name[0] == 0xE5)
            continue;

        if(entry.attr==0x0F)
            continue;

        char filename[20];

        formatName(
            &entry,
            filename);

        printf(
            "%-20s %10u bytes\n",
            filename,
            entry.fileSize);
    }
}


static DirectoryEntry* fat16_findFileWithPos(
    FAT16 *fat,
    const char *filename,
    long *entryPos)
{
    static DirectoryEntry entry;

    fseek(
        fat->image,
        fat->rootOffset,
        SEEK_SET);

    for(int i=0;
        i<fat->boot.rootEntries;
        i++)
    {
        long pos = ftell(fat->image);

        fread(
            &entry,
            sizeof(entry),
            1,
            fat->image);

        if(entry.name[0]==0x00)
            break;

        if((unsigned char)entry.name[0] == 0xE5)
            continue;

        char temp[20];

        formatName(
            &entry,
            temp);

        if(strcmp(temp,filename)==0)
        {
            if(entryPos)
                *entryPos = pos;

            return &entry;
        }
    }

    return NULL;
}

DirectoryEntry* fat16_findFile(
    FAT16 *fat,
    const char *filename)
{
    return fat16_findFileWithPos(fat, filename, NULL);
}

uint16_t fat16_getFatEntry(
    FAT16 *fat,
    uint16_t cluster)
{
    uint16_t value;

    fseek(
        fat->image,
        fat->fatOffset +
        cluster * 2,
        SEEK_SET);

    fread(
        &value,
        sizeof(uint16_t),
        1,
        fat->image);

    return value;
}

int fat16_renameFile(
    FAT16 *fat,
    const char *oldName,
    const char *newName)
{
    long pos;

  
    DirectoryEntry *e =
        fat16_findFileWithPos(
            fat,
            oldName,
            &pos);

    if(!e)
        return 0;

    memset(e->name,' ',8);
    memset(e->ext ,' ',3);

    char name[9]={0};
    char ext[4]={0};

    sscanf(
        newName,
        "%8[^.].%3s",
        name,
        ext);

    memcpy(
        e->name,
        name,
        strlen(name));

    memcpy(
        e->ext,
        ext,
        strlen(ext));

    fseek(
        fat->image,
        pos,
        SEEK_SET);

    fwrite(
        e,
        sizeof(DirectoryEntry),
        1,
        fat->image);

    fflush(fat->image);

    return 1;
}

void fat16_showAttributes(
    DirectoryEntry *e)
{
    printf("\nTamanho: %u\n",
           e->fileSize);

    printf(
        "Cluster Inicial: %u\n",
        e->firstCluster);

    printf(
        "Read Only: %s\n",
        (e->attr & 0x01) ?
        "SIM":"NAO");

    printf(
        "Hidden: %s\n",
        (e->attr & 0x02) ?
        "SIM":"NAO");

    printf(
        "System: %s\n",
        (e->attr & 0x04) ?
        "SIM":"NAO");
}

void fat16_showContent(
    FAT16 *fat,
    DirectoryEntry *e)
{
    uint32_t offset =
        clusterToOffset(
            fat,
            e->firstCluster);

    fseek(
        fat->image,
        offset,
        SEEK_SET);

    char *buffer =
        malloc(
            e->fileSize + 1);

    fread(
        buffer,
        1,
        e->fileSize,
        fat->image);

    buffer[e->fileSize]='\0';

    printf(
        "\nConteudo:\n%s\n",
        buffer);

    free(buffer);
}
void fat16_setFatEntry(
    FAT16 *fat,
    uint16_t cluster,
    uint16_t value)
{
    fseek(
        fat->image,
        fat->fatOffset +
        cluster * 2,
        SEEK_SET);

    fwrite(
        &value,
        sizeof(uint16_t),
        1,
        fat->image);

    fflush(fat->image);
}
uint16_t fat16_findFreeCluster(
    FAT16 *fat)
{
    uint16_t totalClusters =
        (fat->boot.sectorsPerFat *
         fat->boot.bytesPerSector) / 2;

    for(uint16_t i = 2;
        i < totalClusters;
        i++)
    {
        if(fat16_getFatEntry(
            fat,
            i) == 0)
        {
            return i;
        }
    }

    return 0;
}

long fat16_findFreeDirectoryEntry(
    FAT16 *fat)
{
    DirectoryEntry entry;

    fseek(
        fat->image,
        fat->rootOffset,
        SEEK_SET);

    for(int i=0;
        i<fat->boot.rootEntries;
        i++)
    {
        long pos = ftell(
            fat->image);

        fread(
            &entry,
            sizeof(entry),
            1,
            fat->image);

        if(entry.name[0]==0x00 ||
           (unsigned char)entry.name[0]==0xE5)
        {
            return pos;
        }
    }

    return -1;
}

int fat16_deleteFile(
    FAT16 *fat,
    const char *filename)
{
    long pos;

    DirectoryEntry *e =
    fat16_findFileWithPos(
        fat,
        filename,
        &pos);

    if(!e)
        return 0;

    uint16_t cluster =
        e->firstCluster;

    while(cluster >= 2 &&
          cluster < 0xFFF8)
    {
        uint16_t next =
            fat16_getFatEntry(
                fat,
                cluster);

        fat16_setFatEntry(
            fat,
            cluster,
            0x0000);

        cluster = next;
    }

    e->name[0] = (char)0xE5;

    fseek(
        fat->image,
        pos,
        SEEK_SET);

    fwrite(
        e,
        sizeof(DirectoryEntry),
        1,
        fat->image);

    fflush(fat->image);

    return 1;
}
int fat16_insertFile(
    FAT16 *fat,
    const char *hostFile)
{
        FILE *src =
        fopen(hostFile,"rb");

    if(!src)
        return 0;

    fseek(src,0,SEEK_END);

    long fileSize =
        ftell(src);

    rewind(src);

    long dirPos =
        fat16_findFreeDirectoryEntry(
            fat);

    if(dirPos < 0)
    {
        fclose(src);
        return 0;
    }

    uint16_t firstCluster = 0;
    uint16_t previous = 0;

    int clusterSize =
        fat->boot.bytesPerSector *
        fat->boot.sectorsPerCluster;

    long remaining =
        fileSize;

    while(remaining > 0)
    {
        uint16_t cluster =
            fat16_findFreeCluster(
                fat);

        if(cluster == 0)
        {
            fclose(src);
            return 0;
        }

        if(firstCluster == 0)
            firstCluster = cluster;

        if(previous != 0)
        {
            fat16_setFatEntry(
                fat,
                previous,
                cluster);
        }

        previous = cluster;

        uint32_t offset =
            clusterToOffset(
                fat,
                cluster);

        fseek(
            fat->image,
            offset,
            SEEK_SET);

        char buffer[512];

        int bytes =
            remaining > clusterSize ?
            clusterSize :
            remaining;

        fread(
            buffer,
            1,
            bytes,
            src);

        fwrite(
            buffer,
            1,
            bytes,
            fat->image);

        remaining -= bytes;

        fat16_setFatEntry(
            fat,
            cluster,
            0xFFFF);
    }

    DirectoryEntry entry;

    memset(
        &entry,
        0,
        sizeof(entry));

    memset(entry.name,' ',8);
    memset(entry.ext ,' ',3);
        char name[9]={0};
    char ext[4]={0};

    sscanf(
        hostFile,
        "%8[^.].%3s",
        name,
        ext);

    memcpy(
        entry.name,
        name,
        strlen(name));

    memcpy(
        entry.ext,
        ext,
        strlen(ext));

    entry.fileSize =
        fileSize;

    entry.firstCluster =
        firstCluster;
            fseek(
        fat->image,
        dirPos,
        SEEK_SET);

    fwrite(
        &entry,
        sizeof(entry),
        1,
        fat->image);

    fflush(fat->image);

    fclose(src);

    return 1;
}