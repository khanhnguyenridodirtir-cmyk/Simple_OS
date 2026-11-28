# Hệ thống Kiểm thử Phân hệ Quản lý Bộ nhớ, Lập lịch & Tích hợp (`test/`)

Thư mục này chứa bộ kiểm thử đơn vị (Unit Test) và kiểm thử tích hợp (Integration Test) cho toàn bộ hệ điều hành: bộ nhớ vật lý (`MEMPHY`), phân trang 5 cấp 64-bit (`MM64`), thư viện bộ nhớ ảo (`libmem`), lời gọi hệ thống `syscall 17` (`sys_memmap`), cơ chế đồng bộ `DMA`, cũng như hàng đợi ưu tiên (`queue`) và khóa lập lịch đa CPU (`sched`).

---

## 1. Mục đích và Phạm vi Kiểm thử

| Tệp mã nguồn | Target biên dịch | Số lượng Test | Nội dung & Mục tiêu kiểm thử |
| :--- | :--- | :---: | :--- |
| **`test_memphy.c`** | `test_memphy` | **18** (`MP01`–`MP18`) | Kiểm thử quản lý frame vật lý (`RAM`/`SWAP`): khởi tạo dung lượng, cấp phát/thu hồi frame, chống *double-free* và tràn biên, chế độ truy cập ngẫu nhiên/tuần tự, kiểm tra bất biến danh sách `free_fp_list`/`used_fp_list` (`verify_memphy_invariants`) và truy cập đa luồng (`pthread`). |
| **`test_mm64.c`** | `test_mm64` | **33** (`MM01`–`MM33`) | Kiểm thử phân trang 5 cấp 64-bit (`PGD -> P4D -> PUD -> PMD -> PT`, không gian 57-bit): giải mã địa chỉ ảo, thao tác `PTE` (`PRESENT`, `SWAPPED`), ánh xạ nhiều trang (`vmap_page_range`, `vm_map_ram`, `vm_map_kernel`), mở rộng `sbrk` qua `inc_vma_limit`, *Global Page Replacement* giữa nhiều tiến trình, và giải phóng cây bảng trang. |
| **`test_libmem.c`** | `test_libmem` | **24** (`LM01`–`LM24`) | Kiểm thử API bộ nhớ mức người dùng & kernel (`liballoc`, `libfree`, `libread`, `libwrite`, `libkmem_malloc`, `copy_from_user`, `copy_to_user`): phân tuyến 3 vùng `VMA_SMALL`/`MEDIUM`/`LARGE`, tái sử dụng vùng trống (*first-fit*), đọc/ghi xuyên ranh giới trang 4KB, *swap-out/swap-in* bảo toàn dữ liệu, và chặn xung đột `RAW`/`WAR` với `libmem_dma_memcpy`. |
| **`test_syscall17.c`** | `test_syscall17` | **20** (`SC17-01`–`SC17-20`) | Kiểm thử toàn diện lời gọi hệ thống `syscall 17` (`__sys_memmap` qua `libsyscall`): kiểm tra đủ cả 9 phép toán (`SYSMEM_MAP_OP`, `SYSMEM_INC_OP`, `SYSMEM_SWP_OP`, `SYSMEM_IO_READ`, `SYSMEM_IO_WRITE`, `SYSMEM_KMALLOC`, `SYSMEM_KMEM_FREE`, `SYSMEM_COPY_FROM_USER`, `SYSMEM_COPY_TO_USER`), cô lập theo `PID` trong `running_list`, từ chối tham số/thanh ghi/địa chỉ ngoài biên, chống *double-free* vùng kernel và gọi đồng thời từ nhiều tiến trình. |
| **`test_integration_mem.c`** | `test_integration_mem` | **19** (`IT01`–`IT19`) | Kiểm thử tích hợp toàn tuyến (*End-to-End*) kết hợp `User Space -> Syscall 17 -> VMA -> MM64 -> MEMPHY`: cô lập không gian địa chỉ ảo giữa các tiến trình, thay thế trang toàn cục đa tiến trình, bảo vệ vùng nhớ Kernel khỏi truy cập trái phép từ User, copy dữ liệu xuyên trang, thu hồi tài nguyên khi tiến trình kết thúc, và tích hợp truyền `DMA` đa trang. |
| **`test_queue.c`** | `test_queue` | **7 nhóm** (10.000 ops) | Kiểm thử cấu trúc hàng đợi (`enqueue`, `dequeue`, `empty`): xử lý hàng đợi rỗng và con trỏ `NULL`, giữ thứ tự FIFO khi cùng độ ưu tiên, lấy phần tử có giá trị độ ưu tiên nhỏ nhất trước (MLQ), chống tràn mảng quá `MAX_QUEUE_SIZE`, xoay vòng Round-Robin, xóa phần tử ở giữa danh sách và *stress test* 10.000 thao tác ngẫu nhiên. |
| **`test_sched_lock.c`** | `test_sched_lock` | **300 vòng** (12.000 proc) | Kiểm thử an toàn đa luồng (*thread-safety*) của bộ lập lịch (`init_scheduler`, `add_proc`, `get_proc`, `put_proc`, `finish_proc`) với `4 CPU + 1 loader` chạy đồng thời: đảm bảo không mất tiến trình, không chạy trùng 1 tiến trình trên 2 CPU cùng lúc, không rò rỉ trong `running_list` và làm sạch `ready queue` sau mỗi vòng. |
| **`test_helpers.h` / `test_helpers.c`** | *(Dùng chung)* | — | Cung cấp framework chạy test (`TEST_ASSERT`, `TEST_ASSERT_EQ`, `TEST_ASSERT_NEQ`, bảng tổng kết `test_summary`), hàm kiểm tra tính toàn vẹn danh sách frame vật lý và hàm stub `do_dma_start()` phục vụ kiểm thử độc lập không cần phần cứng RTL. |

---

## 2. Yêu cầu trước khi chạy Test

> **Bắt buộc biên dịch hệ điều hành (`make os`) trước khi chạy bất kỳ bài test nào.**
> 
> Lý do: Lệnh `make os` sẽ tự động cấp quyền thực thi và chạy script `src/syscalltbl.sh` để sinh tệp bảng lời gọi hệ thống `src/syscalltbl.lst` (được `src/syscall.c` nhúng trực tiếp bằng chỉ thị `#include`). Nếu chưa có tệp này, quá trình biên dịch các bài test (như `test_mm64`) sẽ báo lỗi thiếu tệp.

Đứng tại **thư mục gốc của dự án** (`Simple_OS/`), chạy:

```bash
make clean
