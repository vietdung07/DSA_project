# Ghi chú khảo sát mã nguồn và quy chuẩn trình bày

- **Ngày khảo sát:** 13/12/2026
- **Dự án:** Hệ thống quản lý khách sạn một cơ sở bằng C++17 (`DSA_project`)
- **Hệ thống biên dịch:** CMake 3.29.2 + Ninja, GCC 16.2.0 (MSYS2 UCRT64), `-std=c++17 -Wall -Wextra -Wpedantic`.

## 1. Phạm vi nghiệp vụ chính thức (6 nhóm nghiệp vụ)
1. Quản lý khách hàng (`CustomerManagement.cpp`): 9 chức năng menu.
2. Quản lý loại phòng (`RoomTypeManagement.cpp`): 8 chức năng menu.
3. Quản lý phòng (`RoomManagement.cpp`): 9 chức năng menu.
4. Quản lý đặt phòng (`BookingManagement.cpp`, 10 chức năng) và Hàng đợi đặt phòng VIP (`VIPBookingQueue.cpp`, menu con mục 11, 5 chức năng).
5. Quản lý lưu trú (`StayManagement.cpp`): 10 chức năng menu.
6. Quản lý hóa đơn và thanh toán (`InvoiceAndPayment.cpp`): 9 chức năng menu.

## 2. Cấu trúc dữ liệu tự cài đặt phục vụ hệ thống (`include/DSA/Structure/`)
- `SingleLinkedList<T>`: `customers`, `roomTypes`, `stays`, `invoices`, `payments`, `vipBookingRequests`, `Stay::GuestIDs`, kết quả tạm `AvailableRooms`. Chỉ có con trỏ `head` và `cap` (không có `tail`).
- `AvlTree<T>`: `rooms` (khóa `(Floor, RoomNumber)`), `bookings` (khóa `Booking.ID`).
- `PriorityQueue<T, Compare>`: dùng cục bộ `PriorityQueue<QueueEntry>` trong `VIPBookingQueue.cpp`; cài đặt trực tiếp bằng cây AVL nội bộ với con trỏ `topNode` lưu cực trị ($O(1)$ `top`, $O(\log n)$ `push`/`pop`).

## 3. Lưu trữ dữ liệu (`Storage.cpp`, `main.cpp`, `menu.cpp`)
- 8 file văn bản thuần trong `data/` định dạng từng dòng với `std::quoted`.
- Nạp một lần khi khởi động (`Storage::Load`), lưu sau mỗi thao tác thay đổi dữ liệu (`FinishMenuAction(true)` trong `menu.cpp`) và lưu trước khi thoát (`main.cpp`).
- Không phân tích Big-O cho Save/Load ở Chương 3; kiểm thử tính toàn vẹn dữ liệu ở Chương 4.

## 4. Tóm tắt quy chuẩn trình bày (HARS 1.0 + `setting.tex` + mẫu bìa HUST)
- Biên dịch bằng **XeLaTeX** + **Biber** (`biblatex`, `style=ieee`, `sorting=none`).
- Khổ giấy A4, lề trái 3.5 cm, phải/trên/dưới 2.5 cm (theo HARS 1.0; ghi rõ khác biệt với `setting.tex` 2 cm trong `report/README.md`).
- Font: Times New Roman 13 pt, giãn dòng 1.15, căn đều 2 lề, `\parskip=6pt`, `\parindent=0pt`, monospace Consolas, sans Arial.
- Trang bìa: khung đôi TikZ kèm logo ĐHBKHN theo ảnh mẫu, có đầy đủ trường bắt buộc và placeholder rõ ràng cho thông tin chưa được cung cấp.
