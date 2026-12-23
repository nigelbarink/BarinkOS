#include "vfs.h"
#include <stdint-gcc.h>
#include "../../klog.h"
#include "../../memory/KernelHeap.h"
// free() lives in KernelHeap

#include "../ata pio/ATAPIO.h"
#include "../partitiontables/mbr/MasterBootRecord.h"
#include "../filesystems/FAT/FAT.h"
#include "vfs_types.h"
#include "../../../CoreLib/Memory.h"
#include <CoreLib/Memory.h>

vfsmount* VirtualFileSystem::rootfs;
int VirtualFileSystem::mount_number = 0;
int VirtualFileSystem::superblock_number =0;
int VirtualFileSystem::filesystem_number =0;

filesystem* VirtualFileSystem::filesystems[4];
FS_SUPER* VirtualFileSystem::superblocks[8];
vfsmount* VirtualFileSystem::mounts[12];

void VirtualFileSystem::Mount(filesystem* fs, const char* name)
{

    vfsmount* mnt_point = (vfsmount*) malloc(sizeof(vfsmount));
    FS_SUPER* sb = fs->mount(fs, name, mnt_point);
    if( sb == nullptr){
        printf("mount failed!\n");
        return;
    }
    mounts[mount_number++] = mnt_point;
    superblocks[superblock_number++] = sb;
    mnt_point->mnt_count = 1;
    rootfs = mnt_point;
}

void VirtualFileSystem::initialize()
{
    // TODO: setup memory pools etc to speed things up
    // a bit
    // TODO: Add a devfs, procfs etc...

    filesystem* fat_fs = (filesystem*) malloc(sizeof (filesystem));
    fat_fs->name = "fat";
    fat_fs->mount = FAT::Mount;
    //register_filesystem(fat_fs);


    // Mount the bootdrive
    // NOTE: for now will hardcode this
    Mount(fat_fs, "/");
};


int VirtualFileSystem::register_filesystem(struct filesystem* fs) {
    // register the filesystem to the kernel.
    filesystems[filesystem_number] = fs;
    filesystem_number++;


}

// Compare an 8.3 on-disk name (space-padded, 11 chars) with a path
// component (e.g. "FONT" vs "FONT    PSF"). Compares case-insensitively,
// padding the short name with spaces up to 11 chars.
static bool name_matches(const char* disk_name, const char* component){
    char padded[12] = {' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',0};
    // copy basename (up to 8 chars or '.')
    int b = 0;
    while (b < 8 && component[b] != 0 && component[b] != '.'){ padded[b] = component[b]; b++; }
    // extension after '.'
    int e = 0;
    if (component[b] == '.'){
        for (b++; e < 3 && component[b] != 0; e++, b++)
            padded[8 + e] = component[b];
    }
    // uppercase both sides and compare all 11 chars
    for (int j = 0; j < 11; j++){
        char a = padded[j], c = disk_name[j];
        if (a >= 'a' && a <= 'z') a -= 32;
        if (c >= 'a' && c <= 'z') c -= 32;
        if (a != c) return false;
    }
    return true;
}

DirectoryNode* VirtualFileSystem::resolve(const char* pathname){
    if (rootfs == nullptr || rootfs->root == nullptr)
        return nullptr;
    if (pathname == nullptr || pathname[0] == 0 || (pathname[0] == '/' && pathname[1] == 0))
        return rootfs->root; // "/" or empty resolves to root

    // copy the path into a mutable buffer (strtok mutates its input)
    char pathbuf[256];
    int pi = 0;
    for (; pathname[pi] != 0 && pi < 255; pi++) pathbuf[pi] = pathname[pi];
    pathbuf[pi] = 0;

    DirectoryNode* current = rootfs->root;
    char* tokstate = nullptr;
    char* component = strtok(pathbuf, "/", &tokstate);

    while (component != nullptr){
        if (current->children == nullptr && current->node != nullptr && current->node->lookup != nullptr)
            current->node->lookup(current->node, current);

        DirectoryNode* found = nullptr;
        for (List* child = current->children; child != nullptr; child = child->next){
            auto* entry = (DirectoryNode*)child->data;
            if (name_matches(entry->name, component)){
                found = entry;
                break;
            }
        }
        if (found == nullptr)
            return nullptr;
        current = found;
        component = strtok(nullptr, "/", &tokstate);
    }
    return current;
}

FILE* VirtualFileSystem::open(const char* pathname, int flags){
    DirectoryNode* node = resolve(pathname);
    if (node == nullptr || node->node == nullptr)
        return nullptr;

    FILE* file = (FILE*) malloc(sizeof(FILE));
    file->root = node->node;
    file->f_pos = 0;
    file->flags = flags;
    file->read = node->node->read;
    file->write = node->node->write;
    return file;
}

int VirtualFileSystem::close (struct FILE* file){
    if (file == nullptr) return -1;
    free(file);
    return 0;
}
int VirtualFileSystem::write(struct FILE* file, const void* buf, unsigned int len){
    if (file == nullptr || file->write == nullptr) return -1;
    int written = file->write(file, buf, len);
    if (written > 0) file->f_pos += written;
    return written;
}
int VirtualFileSystem::read (struct FILE*  file, void* buf, unsigned int len){
    if (file == nullptr || file->read == nullptr) return -1;
    int n = file->read(file, buf, len);
    if (n > 0) file->f_pos += n;
    return n;
}

/*

void fs_discovery(){


        // Mount the boot disk
        // NOTE: we assume for now that it is the only disk in the system
        //      This information could possibly be had from the bootloader (GRUB)
        // We als assume it is the primary device on the Master port.
        ATAPIO::Soft_Reset(ATAPIO_PORT::Primary, DEVICE_DRIVE::MASTER);
        bool isAvailable = ATAPIO::Identify(ATAPIO_PORT::Primary, DEVICE_DRIVE::MASTER);
        if(!isAvailable){
            // PANIC!!!
            printf("Failed to mount root filesystem!\n");
            return;
        }

        auto masterbootrecord = GetPartitions(false);

        for (auto partition : masterbootrecord->TableEntries)
        {
            if(partition.PartitionType == 0x0) continue; // Consider marked as free

            PTR_PARTITION found_partition = (PARTITION*) malloc(sizeof(PARTITION));
            found_partition->Disk = ATAPIO_PORT::Primary | (  DEVICE_DRIVE::MASTER << 16);
            printf("Disk Identifier: 0x%x\n", found_partition->Disk);
            found_partition->Attributes = partition.driveAttribute;
            found_partition->StartAddress = partition.LBA_partition_start;
            found_partition->Sectors = partition.Number_sectors_inPartition;
            found_partition->Fs_hint = partition.PartitionType;


        }

        printf("Found %d partitions on disk!\n", num_partitions);

        for (int i = 0; i < num_partitions; i++)
        {
            auto* partition = _partitions[i];
            // Check the fs_hint for a proper driver
            if ( partition->Fs_hint != 0x06){
                printf("Assumed Unkown filesystem!\n");
                continue;
            }
            // Check if filesystem OK

            printf("Partition Start Address (LBA): 0x%x\n", partition->StartAddress);
            bool valid = FAT::Validate(partition);
            if(!valid)
            {
                printf("Not a valid FAT fs!\n");
                continue;
            }

            // setup FileSystem Description before mounting
            PFS  FS_FAT = (PFS)malloc(sizeof(FILESYSTEM));

            FAT::Info(partition, FS_FAT);

            // Mount the partition/filesystem
        }


}



*/