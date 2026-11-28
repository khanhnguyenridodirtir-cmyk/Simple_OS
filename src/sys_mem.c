/*
 * Copyright (C) 2026 pdnguyen of HCMC University of Technology VNU-HCM
 */

/* Caitoa release
 * Source Code License Grant: The authors hereby grant to Licensee
 * personal permission to use and modify the Licensed Source Code
 * for the sole purpose of studying while attending the course CO2018.
 */

#include "os-mm.h"
#include "../include/syscall.h"
#include "libmem.h"
#include "queue.h"
#include <stdlib.h>
#include "sched.h"
extern void libmem_mmvm_lock(void);
extern void libmem_mmvm_unlock(void);
#ifdef MM64
#include "mm64.h"
#else
#include "mm.h"
#endif

//typedef char BYTE;

int __sys_memmap(struct krnl_t *krnl, uint32_t pid, struct sc_regs* regs)
{
    if (krnl == NULL || regs == NULL)
      return -1;
   uint64_t memop = regs->a1;
   BYTE value;
   /* 
    * TODO THIS DUMMY CREATE EMPTY PROC TO AVOID COMPILER NOTIFY 
    *      need to be eliminated
	*/
    struct pcb_t *caller = sched_find_running_pid_in(krnl->running_list, pid);
    if (caller == NULL)
        return -1;
   

   /*
    * @bksysnet: Please note in the dual spacing design
    *            syscall implementations are in kernel space.
    */

   /* TODO: Traverse proclist to terminate the proc
    *       stcmp to check the process match proc_name
    */

    /* TODO Maching and marking the process */
    /* user process are not allowed to access directly pcb in kernel space of syscall */
    //....
    int ret =0;
   switch (memop) {
   case SYSMEM_MAP_OP:
            /* Reserved process case*/
			ret = vmap_pgd_memset(caller, regs->a2, regs->a3);
            break;
   case SYSMEM_INC_OP:
            ret= inc_vma_limit(caller, regs->a2, regs->a3);
            break;
   case SYSMEM_SWP_OP:
            if (regs->a4 == 0)
                ret =__mm_swap_page_locked(caller, regs->a2, regs->a3); // RAM -> SWAP
            else if (krnl != NULL)
                ret =__swap_cp_page(krnl->active_mswp, regs->a3, krnl->mram, regs->a2); // SWAP -> RAM
            else 
                ret = -1;
            break;
   case SYSMEM_IO_READ:
            ret= MEMPHY_read(krnl->mram, regs->a2, &value);
            regs->a3 = value;
            break;
   case SYSMEM_IO_WRITE:
            ret = MEMPHY_write(krnl->mram, regs->a2, regs->a3);
            break;
   case SYSMEM_KMALLOC: {
            addr_t alloc_addr = 0;
            ret = kmem_sys_malloc(caller, (addr_t)regs->a2, &alloc_addr);
            if (ret == 0)
                regs->a3 = alloc_addr;
            break;
   }
   case SYSMEM_KMEM_FREE:
            ret = kmem_sys_free(caller, (addr_t)regs->a2);
            break;
   case SYSMEM_COPY_FROM_USER:
            ret = kmem_sys_copy_from_user(caller,
                                          (addr_t)regs->a2,
                                          (addr_t)regs->a3,
                                          (uint32_t)regs->a4,
                                          (uint32_t)regs->a5);
            break;
   case SYSMEM_COPY_TO_USER:
            ret = kmem_sys_copy_to_user(caller,
                                        (addr_t)regs->a2,
                                        (addr_t)regs->a3,
                                        (uint32_t)regs->a4,
                                        (uint32_t)regs->a5);
            break;
   default:
            printf("Memop code: %ld\n", memop);
            ret = -1;
            break;
   }
   
   return ret;
}
