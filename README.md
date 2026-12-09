# Hệ thống quản lý khách sạn (DSA_project)

Dự án xây dựng ứng dụng quản lý khách sạn chạy trên console bằng C++17. Các nghiệp vụ được chia thành những module độc lập như khách hàng, phòng, đặt phòng, lưu trú, hóa đơn và bảo trì. README này mô tả cấu trúc và trạng thái hiện tại để các thành viên có thể cùng triển khai.

> **Tình trạng hiện tại:** Các module khách hàng, loại phòng, phòng, booking, lưu trú, hóa đơn/thanh toán và hàng đợi booking VIP đã có luồng nghiệp vụ và hỗ trợ nạp/lưu dữ liệu. Services, undo, vệ sinh, bảo trì và thống kê nằm ngoài phạm vi triển khai hiện tại. Các file `data/` có thể rỗng lúc bắt đầu; cần tạo loại phòng, phòng và khách hàng trước khi tạo booking.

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
│   ├── DSA/
│   │   └── Structure/          # Cấu trúc dữ liệu tự cài đặt
│   ├── data/
│   │   ├── SharedData.hpp      # Kiểu dữ liệu và trạng thái dùng chung
│   │   ├── ManagementHelpers.hpp # Nhập liệu, ngày và tiện ích nghiệp vụ dùng chung
│   │   └── Storage.hpp         # Giao diện nạp/lưu dữ liệu
│   ├── function/               # Khai báo hàm của từng module nghiệp vụ
│   └── ui/
│       └── menu.hpp            # Khai báo các menu console
└── src/
    ├── main.cpp                # Khởi tạo dữ liệu, nạp/lưu, gọi menu chính
    ├── menu.cpp                # Menu chính và các menu con
    ├── Storage.cpp             # Nạp/lưu dữ liệu nghiệp vụ đang hỗ trợ
    └── *.cpp                   # Cài đặt các module nghiệp vụ
```

### File dữ liệu hiện có

| File | Mục đích dự kiến |
|---|---|
| `customers.txt` | Khách hàng |
| `rooms.txt` | Phòng |
| `room_types.txt` | Loại phòng |
| `bookings.txt` | Đặt phòng |
| `stays.txt` | Lượt lưu trú và danh sách khách |
| `invoices.txt` | Hóa đơn |
| `payments.txt` | Thanh toán và hoàn tiền |
| `vip_booking_requests.txt` | Yêu cầu đặt phòng VIP |
| `services.txt` | Dịch vụ |
| `service_usages.txt` | Lượt sử dụng dịch vụ |
| `cleaning_requests.txt` | Yêu cầu vệ sinh |
| `maintenance_requests.txt` | Yêu cầu bảo trì |
| `operation_history.txt` | Lịch sử thao tác dự kiến |

Các file khách hàng, loại phòng, phòng, booking, lưu trú, hóa đơn, thanh toán và yêu cầu VIP được nạp/lưu. Mỗi record nằm trên một dòng; chuỗi được ghi bằng `std::quoted` (hỗ trợ khoảng trắng và dấu nháy), các trường phân tách bằng khoảng trắng. Cờ hoạt động là trường cuối tùy chọn đối với dữ liệu khách hàng, phòng và loại phòng; nếu thiếu, giá trị mặc định là đang hoạt động để tương thích dữ liệu cũ. Dữ liệu sai định dạng, ID trùng, ngày không hợp lệ hoặc tham chiếu không tồn tại sẽ làm quá trình nạp báo lỗi.

Các file services, cleaning, maintenance và operation history chưa được nạp/lưu bởi `Storage`.

Thứ tự trường của các record được hỗ trợ:

| File | Các trường theo thứ tự |
|---|---|
| `customers.txt` | ID, họ tên, điện thoại, email, địa chỉ, số định danh, active (0/1; tùy chọn) |
| `room_types.txt` | ID, tên, sức chứa, giá cơ bản/đêm, mô tả, active (0/1; tùy chọn) |
| `rooms.txt` | tầng, số phòng, ID loại phòng, sức chứa, giá riêng/đêm, trạng thái, mô tả, active (0/1; tùy chọn) |
| `bookings.txt` | ID, ID khách, tầng, số phòng, ngày đặt, ngày nhận, ngày trả, số khách, giá/đêm, tổng giá, tiền cọc, trạng thái, lý do hủy |
| `stays.txt` | ID, ID booking, ID khách chính, tầng, số phòng, ngày check-in thực tế, ngày check-out thực tế (có thể rỗng), trạng thái, số lượng khách lưu trú, các ID khách |
| `invoices.txt` | ID, ID stay, ID khách, ngày phát hành, ngày đến hạn, tiền phòng, tiền dịch vụ, giảm giá, thuế/phụ thu, tổng tiền, trạng thái |
| `payments.txt` | ID, ID hóa đơn, số tiền, ngày giao dịch, phương thức, mã tham chiếu, loại (`Charge`/`Refund`), ID giao dịch gốc (đối với hoàn tiền), lý do |
| `vip_booking_requests.txt` | ID, ID khách, tầng, số phòng (0/0 nếu bất kỳ phòng nào), ngày yêu cầu, ngày nhận, ngày trả, số khách, mức ưu tiên, yêu cầu đặc biệt, trạng thái, người duyệt, ghi chú xử lý |

### Booking Management

- Booking dùng `structure::AvlTree<Booking>` và được sắp xếp/tìm theo `Booking.ID`. Phòng dùng `structure::AvlTree<Room>`, sắp theo `(Floor, RoomNumber)`; cặp này là định danh phòng.
- Khách hàng, loại phòng và các danh sách còn lại trong `SharedData` dùng `structure::SingleLinkedList`. Menu dùng mảng ký tự cố định. Không dùng container STL để lưu dữ liệu nghiệp vụ.
- Mỗi booking tương ứng với một phòng. Trạng thái gồm `Pending`, `Confirmed`, `Cancelled`, `NoShow` và `Completed`.
- Khoảng lưu trú dùng quy ước `[check-in, check-out)`. Phòng bị trùng lịch khi `checkInMoi < checkOutCu && checkInCu < checkOutMoi`; booking đang `Pending` hoặc `Confirmed` giữ phòng.
- Phòng ngừng khai thác, loại phòng ngừng kinh doanh, hoặc phòng ở trạng thái `Cleaning`/`Maintenance` không được chọn. Booking tạo mới có trạng thái `Pending`; xác nhận lại kiểm tra khả dụng, bao gồm cả lưu trú đang hoạt động.
- Tiền đặt cọc được lưu trên booking; khi check-out, hệ thống ghi nhận khoản cọc vào sổ thanh toán của hóa đơn (và ghi nhận hoàn phần dư nếu cọc cao hơn hóa đơn). Check-in và check-out cùng ngày được tính tối thiểu một đêm. Hủy booking/no-show không tự động hoàn cọc.
- Định dạng `bookings.txt`: mã booking, mã khách, tầng, số phòng, ngày tạo, ngày nhận, ngày trả, số khách, giá/đêm, tổng giá, tổng tiền cọc, trạng thái, lý do hủy. Chuỗi dùng `std::quoted`.

### Các nghiệp vụ khác trong phạm vi

- Khách hàng và loại phòng hỗ trợ thêm, sửa, ngừng hoạt động, tìm kiếm, danh sách và lịch sử phù hợp. Phòng được định danh bằng cặp `(tầng, số phòng)` và có kiểm tra khả dụng theo khoảng ngày.
- Lưu trú hỗ trợ check-in/check-out, gia hạn, chuyển phòng, quản lý khách lưu trú và xem lịch sử. Check-out tạo hóa đơn tiền phòng và ghi nhận tiền cọc trong sổ giao dịch; hóa đơn có thể được xem, cập nhật trước khi thanh toán, nhận thanh toán và hoàn tiền.
- Hàng đợi VIP sắp xếp theo mức ưu tiên từ 1 (cao nhất), sau đó theo thời điểm gửi và mã yêu cầu. Duyệt yêu cầu tạo booking đã xác nhận nếu tìm được phòng phù hợp.
- Các loại file dữ liệu trong phạm vi được nạp và lưu bởi `Storage`; các file ngoài phạm vi được giữ nguyên và không được chỉnh sửa bởi chương trình.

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

Các lựa chọn menu hiện được nối từ menu chính gồm khách hàng, phòng, đặt phòng, lưu trú, hóa đơn/thanh toán, vệ sinh/bảo trì và loại phòng. Hàng đợi VIP là menu con của quản lý đặt phòng. Services và thống kê đang bị comment khỏi luồng chọn chính; vệ sinh/bảo trì hiện ngoài phạm vi triển khai.

## Luồng chương trình và dữ liệu

1. `src/main.cpp` lấy đối tượng dùng chung qua `hotel::data::GetSharedData()`.
2. `hotel::storage::Storage::Load()` nạp các tập dữ liệu được hỗ trợ và xác thực tham chiếu trước khi hiển thị menu. Nếu nạp thất bại, chương trình in lỗi và kết thúc.
3. `MainMenu()` điều hướng đến các menu con và hàm nghiệp vụ.
4. Sau mỗi thao tác có thể thay đổi dữ liệu, menu gọi `Storage::Save()` để lưu ngay các tập dữ liệu trong phạm vi. Nếu lưu thất bại, lỗi được hiển thị trước khi tiếp tục. Chương trình vẫn lưu thêm một lần khi thoát bình thường.
5. Sau mỗi thao tác menu, chương trình dừng màn hình để người dùng đọc kết quả trước khi menu được vẽ lại.

`SharedData` là nơi tập hợp dữ liệu dùng chung trong bộ nhớ. Các alias container dùng cấu trúc tự cài đặt trong `include/DSA/Structure/`; Booking và Room dùng AVL để tra cứu theo khóa, danh sách dữ liệu dùng linked list. Không dùng container STL để lưu dữ liệu nghiệp vụ.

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

Sau khi build thành công, có thể chạy `build/DSA_project.exe` trên Windows.

Chưa thấy cấu hình test tự động trong dự án. Nên kiểm tra build sau mỗi thay đổi và kiểm thử thủ công các luồng menu liên quan.

## Trạng thái và lưu ý khi phát triển

- Các module trong phạm vi đã được triển khai; services, undo, vệ sinh, bảo trì và thống kê được loại trừ.
- `Storage.cpp` chỉ nạp/lưu các tập dữ liệu trong phạm vi. Các file của chức năng bị loại trừ không bị ghi đè.
- `Storage` kiểm tra tham chiếu giữa các tập dữ liệu, sức chứa booking, tính hợp lệ của các lượt lưu trú và quan hệ giữa giao dịch hoàn tiền với thanh toán gốc.
- Một số danh sách đã có trong `SharedData`, nhưng `Service`, `ServiceUsage` và các alias tương ứng chưa được đưa vào trạng thái dùng chung.

## Quy ước phối hợp

1. **Chốt mô hình dùng chung trước:** khi thêm hoặc đổi trường trong `SharedData.hpp`, trao đổi với các thành viên phụ trách module và lưu trữ vì thay đổi này có thể ảnh hưởng nhiều nơi.
2. **Giữ ranh giới module:** khai báo hàm ở header tương ứng trong `include/function/`, triển khai ở file cùng tên trong `src/`; phần giao diện menu đặt trong `menu.cpp`.
3. **Dùng chung trạng thái:** nghiệp vụ đọc/cập nhật danh sách qua `SharedData`, tránh tự tạo bản sao dữ liệu toàn cục trong từng module.
4. **Rõ ràng khi lỗi:** kiểm tra dữ liệu đầu vào và kết quả đọc/ghi; báo lỗi cụ thể thay vì âm thầm bỏ qua thao tác.
5. **Phối hợp thay đổi dữ liệu:** nếu đổi định dạng file hoặc quy tắc nghiệp vụ, cập nhật cả nơi đọc/ghi và các luồng nghiệp vụ liên quan.
6. **Xác minh trước khi bàn giao:** build bằng CMake, thử các nhánh thành công và thất bại của chức năng vừa làm, đồng thời ghi rõ phần nào vẫn chưa được triển khai.
