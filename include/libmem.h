/*
 * Copyright (C) 2025 pdnguyen of HCMC University of Technology VNU-HCM
 */

/* Sierra release
 * Source Code License Grant: The authors hereby grant to Licensee
 * personal permission to use and modify the Licensed Source Code
 * for the sole purpose of studying while attending the course CO2018.
 */

#include "common.h"

#define SYSMEM_MAP_OP 1
#define SYSMEM_INC_OP 2
#define SYSMEM_SWP_OP 3
#define SYSMEM_IO_READ 4
#define SYSMEM_IO_WRITE 5
#define SYSMEM_KMALLOC 6
#define SYSMEM_KMEM_FREE 7
#define SYSMEM_COPY_FROM_USER 8
#define SYSMEM_COPY_TO_USER 9

extern struct vm_area_struct *get_vma_by_num(struct mm_struct *mm, int vmaid);
int liballoc(struct pcb_t *, addr_t, uint32_t);
int libfree(struct pcb_t *, uint32_t);
int libread(struct pcb_t*, uint32_t, addr_t, uint32_t*);
int libwrite(struct pcb_t*, BYTE, uint32_t, addr_t);
int libkmem_malloc(struct pcb_t*, uint32_t, uint32_t);
int libkmem_copy_from_user(struct pcb_t*, uint32_t, uint32_t, uint32_t, uint32_t);
int libkmem_copy_to_user(struct pcb_t*, uint32_t, uint32_t, uint32_t, uint32_t);
int libmem_dma_memcpy(struct pcb_t*, uint32_t, uint32_t, uint32_t, uint32_t);
int libmem_dma_inflight(uint32_t pid);
int libmem_dma_blocked(struct pcb_t *proc);
int libmem_dma_complete(uint32_t *pid, uint32_t *src_rg, uint32_t *dst_rg,
                        uint32_t *len);

int kmem_sys_malloc(struct pcb_t *caller, addr_t size, addr_t *alloc_addr);
int kmem_sys_free(struct pcb_t *caller, addr_t addr);
int kmem_sys_copy_from_user(struct pcb_t *caller, addr_t src_addr, addr_t dst_addr, uint32_t offset, uint32_t size);
int kmem_sys_copy_to_user(struct pcb_t *caller, addr_t src_addr, addr_t dst_addr, uint32_t offset, uint32_t size);