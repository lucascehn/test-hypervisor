#include <Hypervisor/Hypervisor.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>

// 1 GB address, where RAM starts
#define RAM_IPA 0x40000000ULL
// RAM_IPA + RAM_SIZE is where RAM ends. Must be a multiple of pagesize
#define RAM_SIZE 0x100000ULL

// https://developer.apple.com/documentation/hypervisor/hypervisor-errors
const char *hv_strerror(hv_return_t r)
{
    switch (r)
    {
    case HV_SUCCESS:
        return "HV_SUCCESS";
    case HV_ERROR:
        return "HV_ERROR";
    case HV_BUSY:
        return "HV_BUSY";
    case HV_BAD_ARGUMENT:
        return "HV_BAD_ARGUMENT";
    case HV_NO_RESOURCES:
        return "HV_NO_RESOURCES";
    case HV_NO_DEVICE:
        return "HV_NO_DEVICE";
    case HV_DENIED:
        return "HV_DENIED";
    case HV_UNSUPPORTED:
        return "HV_UNSUPPORTED";
    default:
        return "unknown";
    }
}

int main()
{
    hv_return_t vm_create_result = hv_vm_create(NULL);
    printf("vm create result: %s\n", hv_strerror(vm_create_result));

    void *ptr = mmap(NULL, RAM_SIZE, PROT_READ | PROT_WRITE, MAP_ANON | MAP_PRIVATE, -1, 0);
    if (ptr == MAP_FAILED)
    {
        perror("mmap");
        return 1;
    }
    printf("mmap result: %p\n", ptr);

    hv_return_t map_result = hv_vm_map(ptr, RAM_IPA, RAM_SIZE, HV_MEMORY_READ | HV_MEMORY_WRITE | HV_MEMORY_EXEC);
    printf("vm map result: %s\n", hv_strerror(map_result));

    hv_return_t unmap_result = hv_vm_unmap(RAM_IPA, RAM_SIZE);
    printf("vm unmap result: %s\n", hv_strerror(unmap_result));

    int munmap_result = munmap(ptr, RAM_SIZE);
    printf("munmap result: %d\n", munmap_result);

    hv_return_t vm_destroy_result = hv_vm_destroy();
    printf("vm destroy result: %s\n", hv_strerror(vm_destroy_result));
}
