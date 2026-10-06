#include <Hypervisor/Hypervisor.h>
#include <stdio.h>

const char *hv_strerror(hv_return_t r) {
    switch (r) {
        case HV_SUCCESS:      return "HV_SUCCESS";
        case HV_ERROR:        return "HV_ERROR";
        case HV_BUSY:         return "HV_BUSY";
        case HV_BAD_ARGUMENT: return "HV_BAD_ARGUMENT";
        case HV_NO_RESOURCES: return "HV_NO_RESOURCES";
        case HV_NO_DEVICE:    return "HV_NO_DEVICE";
        case HV_DENIED:       return "HV_DENIED";
        case HV_UNSUPPORTED:  return "HV_UNSUPPORTED";
        default:              return "unknown";
    }
}

int main() {
    hv_return_t vm_create_result = hv_vm_create(NULL);	
    printf("vm create result: %s\n", hv_strerror(vm_create_result));
    hv_return_t vm_destroy_result = hv_vm_destroy();
    printf("vm destroy result: %s\n", hv_strerror(vm_destroy_result));
}
