# Hệ thống quản lý khách sạn (DSA_project)

Dự án xây dựng ứng dụng quản lý khách sạn chạy trên console bằng C++17. Các nghiệp vụ được chia thành những module độc lập như khách hàng, phòng, đặt phòng, lưu trú, hóa đơn và bảo trì. README này mô tả cấu trúc và trạng thái hiện tại để các thành viên có thể cùng triển khai.

> **Tình trạng hiện tại:** các menu và khai báo hàm đã tạo khung cho nhiều nghiệp vụ, nhưng phần lớn hàm trong `src/` mới chứa mô tả các bước dự kiến hoặc còn để trống. Các cấu trúc dữ liệu nghiệp vụ (ngoài `Customer`) cũng đang là TODO; các file trong `data/` hiện rỗng. Vì vậy, không nên xem các nghiệp vụ hoặc lưu trữ dữ liệu là đã hoàn thiện.

## Mục lục

- [Cấu trúc dự án](#cấu-trúc-dự-án)
- [Các module nghiệp vụ](#các-module-nghiệp-vụ)
- [Luồng chương trình và dữ liệu](#luồng-chương-trình-và-dữ-liệu)
- [Công nghệ và biên dịch](#công-nghệ-và-biên-dịch)
- [Trạng thái và lưu ý khi phát triển](#trạng-thái-và-lưu-ý-khi-phát-triển)
- [Quy ước phối hợp](#quy-ước-phối-hợp)

## Cấu trúc dự án

```text
DSA_project/
├── CMakeLists.txt
├── README.md
├── data/                       # Các file dữ liệu dạng text, hiện đang rỗng
├── include/
│   ├── data/
│   │   ├── SharedData.hpp      # Kiểu dữ liệu và trạng thái dùng chung
│   │   └── Storage.hpp         # Giao diện nạp/lưu dữ liệu
│   ├── function/               # Khai báo hàm của từng module nghiệp vụ
│   └── ui/
│       └── menu.hpp            # Khai báo các menu console
└── src/
    ├── main.cpp                # Khởi tạo dữ liệu, nạp/lưu, gọi menu chính
    ├── menu.cpp                # Menu chính và các menu con
    ├── Storage.cpp             # Cài đặt lớp lưu trữ (hiện còn stub)
    └── *.cpp                   # Cài đặt các module nghiệp vụ
```

### File dữ liệu hiện có

| File | Mục đích dự kiến |
|---|---|
| `customers.txt` | Khách hàng |
| `rooms.txt` | Phòng |
| `room_types.txt` | Loại phòng |
| `bookings.txt` | Đặt phòng |
| `stays.txt` | Lượt lưu trú |
| `invoices.txt` | Hóa đơn |
| `payments.txt` | Thanh toán |
| `services.txt` | Dịch vụ |
| `service_usages.txt` | Lượt sử dụng dịch vụ |
| `cleaning_requests.txt` | Yêu cầu vệ sinh |
| `maintenance_requests.txt` | Yêu cầu bảo trì |
| `vip_booking_requests.txt` | Yêu cầu đặt phòng VIP |
| `operation_history.txt` | Lịch sử thao tác dự kiến |

Định dạng từng dòng, quy tắc phân tách trường, xử lý dữ liệu lỗi và chính sách ghi file cần được thống nhất khi triển khai lớp lưu trữ. Không tự ý đổi định dạng file khi chưa cập nhật các module liên quan.

## Các module nghiệp vụ

Các header trong `include/function/` là giao diện dự kiến; mỗi module tương ứng với một file `.cpp` trong `src/`.

| Module | Tệp header | Trách nhiệm dự kiến |
|---|---|---|
| Khách hàng | `CustomerManagement.hpp` | Thêm/cập nhật/ngừng hoạt động, tìm kiếm, xem danh sách và lịch sử khách hàng |
| Phòng | `RoomManagement.hpp` | Quản lý phòng, trạng thái phòng và lịch sử sử dụng |
| Loại phòng | `RoomTypeManagement.hpp` | Quản lý loại phòng, giá và danh sách phòng theo loại |
| Đặt phòng | `BookingManagement.hpp` | Tạo/cập nhật/xác nhận/hủy đặt phòng, kiểm tra phòng trống, đặt cọc và no-show |
| Lưu trú | `StayManagement.hpp` | Check-in/check-out, gia hạn, chuyển phòng, cập nhật khách và xem lịch sử |
| Dịch vụ | `ServiceManagement.hpp` | Quản lý dịch vụ và ghi nhận/cập nhật/hủy lượt sử dụng |
| Hóa đơn và thanh toán | `InvoiceAndPayment.hpp` | Quản lý hóa đơn, ghi nhận/hoàn tiền và xem lịch sử thanh toán |
| Vệ sinh và bảo trì | `MaintenanceManagement.hpp` | Tạo, cập nhật, hủy và tra cứu yêu cầu vệ sinh/bảo trì |
| Thống kê và báo cáo | `StatisticsAndReports.hpp` | Báo cáo doanh thu, công suất phòng, đặt phòng, lưu trú và vận hành |
| Hàng đợi VIP | `VIPBookingQueue.hpp` | Tiếp nhận, xem, xử lý ưu tiên và hủy yêu cầu đặt phòng VIP |

Các lựa chọn menu hiện được nối từ menu chính gồm khách hàng, phòng, đặt phòng, lưu trú, hóa đơn/thanh toán, vệ sinh/bảo trì và loại phòng. Menu dịch vụ và thống kê đang bị comment khỏi luồng chọn chính; menu hàng đợi VIP có hàm nhưng chưa được nối vào menu chính.

## Luồng chương trình và dữ liệu

1. `src/main.cpp` lấy đối tượng dùng chung qua `hotel::data::GetSharedData()`.
2. `hotel::storage::Storage::Load()` được gọi trước khi hiển thị menu. Nếu nạp thất bại, chương trình in lỗi và kết thúc.
3. `MainMenu()` điều hướng đến các menu con và hàm nghiệp vụ.
4. Khi thoát menu, `Storage::Save()` được gọi để lưu dữ liệu; lỗi lưu được in ra và chương trình trả mã lỗi.

`SharedData` là nơi tập hợp các danh sách để các module làm việc trên cùng một trạng thái trong bộ nhớ. Các kiểu nghiệp vụ được định nghĩa tại `include/data/SharedData.hpp`; hiện chỉ `Customer` có các trường cụ thể, phần lớn kiểu còn lại chưa được mô hình hóa. `Storage` khai báo đọc/ghi cho một số danh sách, nhưng các hàm trong `src/Storage.cpp` hiện chưa có phần xử lý.

## Công nghệ và biên dịch

- C++17 (không bật phần mở rộng riêng của compiler).
- CMake 3.16 trở lên.
- Trình biên dịch C++ tương thích, ví dụ MSVC hoặc GCC/Clang.
- Giao diện hiện sử dụng lệnh console Windows như `cls` và `pause`; môi trường Windows phù hợp nhất với bản hiện tại.

Lệnh cấu hình và build từ thư mục gốc:

```powershell
cmake -S . -B build
cmake --build build
```

**Lưu ý về trạng thái build của worktree hiện tại:** `CMakeLists.txt` đang liệt kê `src/UndoOperation.cpp`, nhưng file đó không có trong cây source hiện tại. CMake có thể dừng ở bước cấu hình cho đến khi nhóm thống nhất cập nhật danh sách source hoặc khôi phục module tương ứng. Sau khi build thành công, có thể chạy `build/DSA_project.exe` trên Windows.

Chưa thấy cấu hình test tự động trong dự án. Nên kiểm tra build sau mỗi thay đổi và kiểm thử thủ công các luồng menu liên quan.

## Trạng thái và lưu ý khi phát triển

- Các hàm nghiệp vụ hiện chủ yếu là khung mô tả quy trình, chưa thực hiện nhập liệu, kiểm tra điều kiện, cập nhật trạng thái hay tính toán.
- `VIPBookingQueue.cpp` có các hàm rỗng.
- `Storage.cpp` có các hàm nạp/lưu chưa cài đặt. Các file `data/*.txt` đều đang rỗng; chức năng lưu dữ liệu qua các file chưa sẵn sàng.
- Một số danh sách đã có trong `SharedData`, nhưng `Service`, `ServiceUsage` và các alias tương ứng chưa được đưa vào trạng thái dùng chung.
- Cần thống nhất mô hình ID, trạng thái nghiệp vụ, định dạng ngày/giờ, quy tắc giá và định dạng lưu trữ trước khi nhiều module phụ thuộc vào chúng.
- Build có thể phát sinh cảnh báo do các hàm stub chưa trả kết quả; cảnh báo hoặc lỗi build không nên được che bằng giá trị trả về giả.

## Quy ước phối hợp

1. **Chốt mô hình dùng chung trước:** khi thêm hoặc đổi trường trong `SharedData.hpp`, trao đổi với các thành viên phụ trách module và lưu trữ vì thay đổi này có thể ảnh hưởng nhiều nơi.
2. **Giữ ranh giới module:** khai báo hàm ở header tương ứng trong `include/function/`, triển khai ở file cùng tên trong `src/`; phần giao diện menu đặt trong `menu.cpp`.
3. **Dùng chung trạng thái:** nghiệp vụ đọc/cập nhật danh sách qua `SharedData`, tránh tự tạo bản sao dữ liệu toàn cục trong từng module.
4. **Rõ ràng khi lỗi:** kiểm tra dữ liệu đầu vào và kết quả đọc/ghi; báo lỗi cụ thể thay vì âm thầm bỏ qua thao tác.
5. **Phối hợp thay đổi dữ liệu:** nếu đổi định dạng file hoặc quy tắc nghiệp vụ, cập nhật cả nơi đọc/ghi và các luồng nghiệp vụ liên quan.
6. **Xác minh trước khi bàn giao:** build bằng CMake, thử các nhánh thành công và thất bại của chức năng vừa làm, đồng thời ghi rõ phần nào vẫn chưa được triển khai.
