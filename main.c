#include <Hypervisor/Hypervisor.h>
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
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

const char *hv_exit_reason_str(hv_exit_reason_t r)
{
    switch (r)
    {
    case HV_EXIT_REASON_CANCELED:
        return "HV_EXIT_REASON_CANCELED";
    case HV_EXIT_REASON_EXCEPTION:
        return "HV_EXIT_REASON_EXCEPTION";
    case HV_EXIT_REASON_VTIMER_ACTIVATED:
        return "HV_EXIT_REASON_VTIMER_ACTIVATED";
    case HV_EXIT_REASON_UNKNOWN:
        return "HV_EXIT_REASON_UNKNOWN";
    default:
        return "unknown";
    }
}

int main()
{
    hv_return_t vm_create_result = hv_vm_create(NULL);
    printf("vm create result: %s\n", hv_strerror(vm_create_result));

    // Isolated process memory not backed by a file.
    void *ptr = mmap(NULL, RAM_SIZE, PROT_READ | PROT_WRITE, MAP_ANON | MAP_PRIVATE, -1, 0);
    if (ptr == MAP_FAILED)
    {
        perror("mmap");
        return 1;
    }
    printf("mmap result: %p\n", ptr);

    // ARM64 instructions are always 32 bits.
    uint32_t *ram_ptr = (uint32_t *)ptr;
    ram_ptr[0] = 0xD2800540; // MOV X0, #42
    // Trap out of guest and back to us, the hypervisor.
    ram_ptr[1] = 0xD4000002; // HVC #0

    hv_return_t map_result = hv_vm_map(ptr, RAM_IPA, RAM_SIZE, HV_MEMORY_READ | HV_MEMORY_WRITE | HV_MEMORY_EXEC);
    printf("vm map result: %s\n", hv_strerror(map_result));

    hv_vcpu_t vcpu;
    hv_vcpu_exit_t *vcpu_exit;
    hv_return_t vcpu_create_result = hv_vcpu_create(&vcpu, &vcpu_exit, NULL);
    printf("vcpu create result: %s\n", hv_strerror(vcpu_create_result));

    hv_return_t hv_vcpu_set_pc_result = hv_vcpu_set_reg(vcpu, HV_REG_PC, RAM_IPA);
    printf("vcpu set pc result: %s\n", hv_strerror(hv_vcpu_set_pc_result));
    // Current Program Status Register (CPSR) is a 32-bit register that contains the current state of the processor.
    // Start in kernel mode with interrupts disabled. See https://developer.apple.com/documentation/hypervisor/hv_reg_t?language=objc
    hv_return_t hv_vcpu_set_cpsr_result = hv_vcpu_set_reg(vcpu, HV_REG_CPSR, 0x3C5);
    printf("vcpu set cpsr result: %s\n", hv_strerror(hv_vcpu_set_cpsr_result));

    hv_return_t vcpu_run_result = hv_vcpu_run(vcpu);
    printf("vcpu run result: %s\n", hv_strerror(vcpu_run_result));

    uint64_t x0_value;
    hv_return_t hv_vcpu_get_x0_result = hv_vcpu_get_reg(vcpu, HV_REG_X0, &x0_value);
    printf("vcpu get x0 result: %s\n", hv_strerror(hv_vcpu_get_x0_result));
    // Should be 42!
    assert(x0_value == 42);
    printf("vcpu x0 value: %llu\n", x0_value);

    hv_exit_reason_t exit_reason = vcpu_exit->reason;
    printf("vcpu exit reason: %s\n", hv_exit_reason_str(exit_reason));
    // 0x16 is exception class for hvc (hypervisor call) executed in aarch64.
    // 0x20 is instruction fetched from unmapped guest address (happens when i do not set ram_ptr[0])
    // empty ram is zeroes. guest hits undefined instruction.
    uint64_t esr = vcpu_exit->exception.syndrome;
    printf("syndrome: 0x%llx, EC: 0x%llx\n", esr, (esr >> 26) & 0x3f);

    hv_return_t vcpu_destroy_result = hv_vcpu_destroy(vcpu);
    printf("vcpu destroy result: %s\n", hv_strerror(vcpu_destroy_result));

    hv_return_t unmap_result = hv_vm_unmap(RAM_IPA, RAM_SIZE);
    printf("vm unmap result: %s\n", hv_strerror(unmap_result));

    int munmap_result = munmap(ptr, RAM_SIZE);
    printf("munmap result: %d\n", munmap_result);

    hv_return_t vm_destroy_result = hv_vm_destroy();
    printf("vm destroy result: %s\n", hv_strerror(vm_destroy_result));
}
