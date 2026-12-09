# Hướng dẫn menu và quy trình nghiệp vụ

Tài liệu mô tả các lựa chọn đang hiển thị trong menu chương trình, thứ tự xử lý của từng chức năng và các điều kiện chính cần đáp ứng. Các bước thao tác theo số menu hiện tại trong `src/menu.cpp`.

## 1. Quy ước chung

1. Từ menu chính, chọn phân hệ cần làm việc; nhập `0` trong menu con để quay lại.
2. Nhập mã khách hàng hoặc CCCD/hộ chiếu khi chương trình yêu cầu định danh khách.
3. Ngày nhập theo định dạng `YYYY-MM-DD`. Ngày trả phòng phải sau ngày nhận phòng; khoảng ngày được hiểu là `[ngày nhận, ngày trả)`.
4. Các thao tác thêm, sửa, hủy, xác nhận, thanh toán hoặc cập nhật trạng thái thường yêu cầu xác nhận `y/n`. Chỉ xác nhận sau khi đã kiểm tra thông tin xem trước.
5. Sau một lựa chọn, màn hình dừng để đọc kết quả. Các thao tác làm thay đổi dữ liệu được lưu ngay; khi lưu lỗi, chương trình in thông báo lỗi.
6. Phòng được định danh bằng cặp **tầng – số phòng**. Tạo phòng và đặt phòng phải dùng đúng cặp này.
7. Các mục vệ sinh/bảo trì hiện chỉ là khung menu; chưa thực hiện nghiệp vụ hoặc lưu dữ liệu. Services, thống kê và undo không nằm trong menu chính hiện tại.

## 2. Menu chính

| Chọn | Phân hệ | Mục đích |
|---|---|---|
| 1 | Quản lý khách hàng | Hồ sơ và lịch sử khách |
| 2 | Quản lý phòng | Phòng, khả dụng và trạng thái vận hành |
| 3 | Quản lý đặt phòng | Booking và menu con hàng đợi VIP |
| 4 | Quản lý lưu trú | Check-in, check-out và các thay đổi trong kỳ lưu trú |
| 5 | Hóa đơn và thanh toán | Lập hóa đơn, thu tiền, hoàn tiền |
| 6 | Vệ sinh và bảo trì | Menu khung, hiện chưa triển khai |
| 7 | Quản lý loại phòng | Loại phòng, sức chứa và giá cơ bản |
| 0 | Thoát chương trình | Lưu dữ liệu và kết thúc |

## 3. Quản lý khách hàng

Chọn `1` tại menu chính.

| Chọn | Chức năng | Các bước tuần tự |
|---|---|---|
| 1 | Thêm khách hàng | 1. Nhập CCCD/hộ chiếu và kiểm tra chưa được dùng. 2. Nhập họ tên, điện thoại, email, địa chỉ. 3. Xem hồ sơ dự kiến. 4. Xác nhận để tạo mã khách và lưu hồ sơ. |
| 2 | Cập nhật thông tin | 1. Nhập mã khách hoặc CCCD/hộ chiếu. 2. Chọn trường cần sửa. 3. Nhập giá trị mới; số định danh mới không được trùng khách khác. 4. Xem thông tin mới và xác nhận lưu. |
| 3 | Ngừng hoạt động khách hàng | 1. Tìm khách bằng mã hoặc số định danh. 2. Hệ thống kiểm tra khách không có lưu trú đang mở, booking Pending/Confirmed còn hiệu lực và hóa đơn còn nợ. 3. Nếu đủ điều kiện, xem hồ sơ và xác nhận ngừng hoạt động. Lịch sử khách được giữ lại. |
| 4 | Tìm kiếm khách hàng | 1. Nhập từ khóa là mã, tên, CCCD/hộ chiếu, điện thoại, email hoặc địa chỉ. 2. Xem các khách có thông tin khớp. |
| 5 | Hiển thị danh sách khách hàng | 1. Chọn lọc khách đang hoạt động, đã ngừng hoặc tất cả. 2. Xem danh sách kết quả. |
| 6 | Xem chi tiết khách hàng | 1. Nhập mã hoặc số định danh. 2. Xem hồ sơ. 3. Có thể chọn cập nhật, xem booking, xem lưu trú hoặc xem giao dịch của khách. |
| 7 | Lịch sử giao dịch khách hàng | 1. Nhập mã hoặc số định danh. 2. Xem hóa đơn, số tiền, số dư và các khoản thu/hoàn liên quan. |
| 8 | Lịch sử đặt phòng | 1. Nhập mã hoặc số định danh. 2. Xem các booking của khách, phòng, khoảng ngày và trạng thái. |
| 9 | Lịch sử lưu trú | 1. Nhập mã hoặc số định danh. 2. Xem các stay mà khách là khách chính hoặc khách lưu trú. |
| 0 | Quay lại | Trở về menu chính. |

## 4. Quản lý phòng

Chọn `2` tại menu chính. Phòng phải tham chiếu một loại phòng đã tồn tại và còn hoạt động.

| Chọn | Chức năng | Các bước tuần tự |
|---|---|---|
| 1 | Thêm phòng | 1. Nhập tầng và số phòng; cặp này phải chưa tồn tại. 2. Chọn loại phòng đang hoạt động. 3. Nhập sức chứa, giá riêng (nhập `0` để dùng giá loại phòng) và mô tả. 4. Xem thông tin, xác nhận thêm. Phòng mới bắt đầu ở trạng thái Available. |
| 2 | Cập nhật thông tin phòng | 1. Nhập tầng và số phòng. 2. Chọn loại phòng, sức chứa, giá riêng hoặc mô tả cần sửa. 3. Nhập giá trị mới. 4. Hệ thống kiểm tra loại phòng và không cho giảm sức chứa thấp hơn booking còn hiệu lực hoặc stay đang hoạt động. 5. Xem và xác nhận lưu. |
| 3 | Ngừng khai thác phòng | 1. Nhập định danh tầng – số phòng. 2. Hệ thống kiểm tra phòng không có stay đang mở và không có booking Pending/Confirmed chưa kết thúc. 3. Xem thông tin và xác nhận ngừng khai thác. Lịch sử phòng được giữ lại. |
| 4 | Tìm kiếm phòng | 1. Nhập từ khóa như tầng, số phòng, mã/tên loại phòng, sức chứa, trạng thái hoặc mô tả. 2. Xem các phòng khớp. |
| 5 | Hiển thị danh sách phòng | 1. Chọn tất cả, đang khai thác hoặc đã ngừng khai thác. 2. Xem danh sách. |
| 6 | Xem chi tiết phòng | 1. Nhập tầng và số phòng. 2. Xem thông tin phòng, các booking còn hiệu lực và stay đang mở. |
| 7 | Kiểm tra tình trạng phòng | 1. Nhập ngày nhận và trả. 2. Có thể nhập mã loại phòng hoặc để trống. 3. Nhập sức chứa tối thiểu hoặc `0` để bỏ qua. 4. Xem phòng phù hợp và tình trạng khả dụng trong khoảng ngày. |
| 8 | Lịch sử sử dụng phòng | 1. Nhập tầng và số phòng. 2. Nhập ngày bắt đầu và kết thúc cần xem. 3. Xem booking/stay có giao với khoảng thời gian. |
| 9 | Cập nhật trạng thái vận hành | 1. Nhập tầng và số phòng. 2. Chọn Available, Cleaning hoặc Maintenance. 3. Hệ thống từ chối đổi trạng thái nếu phòng còn stay đang hoạt động. 4. Xác nhận cập nhật. |
| 10 | Quản lý loại phòng | Mở menu loại phòng được mô tả ở mục 8. |
| 0 | Quay lại | Trở về menu chính. |

## 5. Quản lý đặt phòng

Chọn `3` tại menu chính. Một booking đặt một phòng. Booking mới ở trạng thái Pending và cần được xác nhận riêng.

| Chọn | Chức năng | Các bước tuần tự |
|---|---|---|
| 1 | Tạo đặt phòng mới | 1. Nhập mã khách hoặc CCCD/hộ chiếu; khách phải đang hoạt động. 2. Nhập ngày nhận, ngày trả, số khách. 3. Hệ thống liệt kê phòng đang khai thác, đủ sức chứa và không vướng booking/stay trong khoảng ngày. 4. Chọn tầng và số phòng từ danh sách. 5. Xem giá mỗi đêm và tổng tiền dự kiến. 6. Xác nhận tạo booking Pending. |
| 2 | Cập nhật đặt phòng | 1. Nhập mã booking; chỉ booking Pending được sửa. 2. Nhập ngày mới, số khách và chọn phòng khả dụng. 3. Hệ thống tính lại giá/tổng tiền và kiểm tra tiền cọc. 4. Xem thay đổi, xác nhận lưu. |
| 3 | Xác nhận đặt phòng | 1. Nhập mã booking Pending. 2. Hệ thống kiểm tra khách còn hoạt động, booking chưa hết hạn và phòng vẫn khả dụng. 3. Xem thông tin, xác nhận chuyển sang Confirmed. |
| 4 | Hủy đặt phòng | 1. Nhập mã booking Pending hoặc Confirmed. 2. Nhập lý do hủy. 3. Xem thông tin và xác nhận. Tiền cọc không tự động hoàn khi hủy. |
| 5 | Tìm kiếm đặt phòng | 1. Nhập mã booking, mã/tên khách, định danh phòng hoặc ngày. 2. Xem các booking khớp. |
| 6 | Hiển thị danh sách đặt phòng | 1. Chọn tất cả hoặc lọc theo Pending, Confirmed, Cancelled, No-show, Completed. 2. Xem danh sách. |
| 7 | Xem chi tiết đặt phòng | 1. Nhập mã booking. 2. Xem khách, phòng, ngày, số khách, giá, tiền cọc và trạng thái. |
| 8 | Kiểm tra phòng trống | 1. Nhập ngày nhận, ngày trả và sức chứa tối thiểu. 2. Xem danh sách phòng phù hợp trong khoảng ngày. |
| 9 | Ghi nhận tiền đặt cọc | 1. Nhập mã booking Confirmed. 2. Xem tổng giá và số tiền còn có thể đặt cọc. 3. Nhập khoản cọc dương, không vượt phần còn lại. 4. Xác nhận cập nhật. |
| 10 | Ghi nhận khách không đến | 1. Nhập mã booking Confirmed. 2. Chỉ thực hiện từ ngày nhận phòng trở đi và khi booking chưa có stay check-in. 3. Xác nhận chuyển booking sang No-show. Tiền cọc không tự động hoàn/khấu trừ. |
| 11 | Hàng đợi đặt phòng VIP | Mở menu VIP con, trình bày ở mục 9. |
| 0 | Quay lại | Trở về menu chính. |

## 6. Quản lý lưu trú

Chọn `4` tại menu chính.

| Chọn | Chức năng | Các bước tuần tự |
|---|---|---|
| 1 | Check-in | 1. Nhập mã booking Confirmed; hôm nay phải thuộc khoảng ngày booking. 2. Hệ thống kiểm tra phòng đang khai thác, không Cleaning/Maintenance/Occupied và chưa có stay khác đang mở. 3. Nhập số khách thực tế không vượt sức chứa; nhập mã khách cho từng người. 4. Xem stay dự kiến và xác nhận. Hệ thống tạo stay Active và đánh dấu phòng Occupied. |
| 2 | Check-out | 1. Nhập mã stay Active; không thể check-out trước ngày check-in. 2. Hệ thống tính số đêm (tối thiểu một đêm), lập hóa đơn tiền phòng và áp dụng tiền cọc. 3. Nếu tiền cọc vượt hóa đơn, xác nhận hoàn phần thừa. 4. Xác nhận check-out. Stay và booking hoàn tất; trạng thái phòng được cập nhật theo các stay còn mở. |
| 3 | Gia hạn lưu trú | 1. Nhập mã stay Active. 2. Nhập ngày trả mới muộn hơn ngày hiện tại dự kiến. 3. Hệ thống kiểm tra booking khác có giữ phòng trong phần gia hạn và tính lại tổng tiền. 4. Xem số tiền mới, xác nhận cập nhật. |
| 4 | Chuyển phòng | 1. Nhập mã stay Active. 2. Nhập tầng và số phòng mới. 3. Hệ thống kiểm tra phòng đích không Occupied, đủ sức chứa và không vướng booking/stay khác trong khoảng sử dụng còn lại. 4. Tính lại giá và tổng tiền. 5. Xác nhận; cập nhật phòng trên stay/booking và trạng thái hai phòng. |
| 5 | Thêm khách lưu trú | 1. Nhập mã stay Active. 2. Hệ thống kiểm tra còn sức chứa. 3. Nhập mã hoặc số định danh của khách đang hoạt động, chưa có trong stay. 4. Xác nhận thêm khách. |
| 6 | Cập nhật khách lưu trú | 1. Nhập mã stay Active. 2. Nhập khách hiện tại cần thay và khách thay thế. 3. Hệ thống kiểm tra khách cũ thuộc stay, khách mới đang hoạt động và chưa có trong stay. 4. Xác nhận thay thế. |
| 7 | Xem chi tiết lưu trú | 1. Nhập mã stay. 2. Xem booking, khách, phòng, ngày check-in/out, danh sách khách và trạng thái. |
| 8 | Tìm kiếm lưu trú | 1. Nhập từ khóa stay, booking, phòng, khách hoặc ngày. 2. Xem các stay khớp. |
| 9 | Hiển thị danh sách khách đang lưu trú | Hiển thị toàn bộ stay có trạng thái Active. |
| 10 | Lịch sử lưu trú | 1. Nhập mã khách/CCCD; để trống để xem tất cả. 2. Xem các stay liên quan và trạng thái. |
| 0 | Quay lại | Trở về menu chính. |

## 7. Hóa đơn và thanh toán

Chọn `5` tại menu chính. Check-out cũng tự tạo hóa đơn; mục tạo hóa đơn thủ công dùng cho stay đã hoàn tất chưa có hóa đơn.

| Chọn | Chức năng | Các bước tuần tự |
|---|---|---|
| 1 | Tạo hóa đơn | 1. Nhập mã stay Completed chưa có hóa đơn. 2. Hệ thống tính tiền phòng theo số đêm (tối thiểu một đêm). 3. Nhập giảm giá và thuế/phụ thu; các giá trị phải hợp lệ. 4. Xem tổng tiền, xác nhận tạo. |
| 2 | Xem chi tiết hóa đơn | 1. Nhập mã hóa đơn. 2. Xem các khoản, tổng tiền, số đã thanh toán, số dư và giao dịch liên quan. |
| 3 | Tìm kiếm hóa đơn | 1. Nhập mã hóa đơn, stay, khách hoặc từ khóa trạng thái. 2. Xem hóa đơn khớp. |
| 4 | Hiển thị danh sách hóa đơn | 1. Chọn tất cả hoặc lọc Unpaid, PartiallyPaid, Paid, Cancelled. 2. Xem danh sách. |
| 5 | Cập nhật hóa đơn | 1. Nhập mã hóa đơn. 2. Hệ thống từ chối hóa đơn đã hủy hoặc đã có thanh toán. 3. Nhập giảm giá và thuế/phụ thu mới. 4. Xem tổng tiền sau sửa, xác nhận lưu. |
| 6 | Ghi nhận thanh toán | 1. Nhập mã hóa đơn chưa hủy. 2. Xem số dư; hóa đơn đã thanh toán thì không nhận thêm tiền. 3. Nhập số tiền không vượt số dư, phương thức và mã tham chiếu nếu có. 4. Xác nhận ghi giao dịch. |
| 7 | Lịch sử thanh toán | 1. Nhập mã hóa đơn, mã khách hoặc CCCD. 2. Xem các khoản thu/hoàn phù hợp. |
| 8 | Hoàn tiền | 1. Nhập mã giao dịch thu tiền gốc. 2. Hệ thống tính phần còn có thể hoàn. 3. Nhập số tiền hoàn, phương thức, lý do và mã tham chiếu nếu có. 4. Xác nhận tạo giao dịch Refund liên kết với giao dịch gốc. |
| 9 | Chi tiết giao dịch thanh toán | 1. Nhập mã giao dịch. 2. Xem thông tin giao dịch, hóa đơn liên quan và số tiền đã hoàn nếu là giao dịch thu. |
| 0 | Quay lại | Trở về menu chính. |

## 8. Quản lý loại phòng

Chọn `7` tại menu chính hoặc chọn `10` từ menu quản lý phòng.

| Chọn | Chức năng | Các bước tuần tự |
|---|---|---|
| 1 | Thêm loại phòng | 1. Nhập tên. 2. Nhập sức chứa chuẩn và giá cơ bản lớn hơn 0. 3. Nhập mô tả/tiện nghi. 4. Xem trước, xác nhận tạo loại phòng. |
| 2 | Cập nhật loại phòng | 1. Nhập mã loại đang hoạt động. 2. Chọn tên, sức chứa chuẩn, giá cơ bản hoặc mô tả. 3. Nhập giá trị hợp lệ. 4. Xem thông tin mới, xác nhận lưu. |
| 3 | Ngừng kinh doanh loại phòng | 1. Nhập mã loại. 2. Hệ thống từ chối nếu còn phòng đang khai thác thuộc loại này. 3. Xem thông tin và xác nhận ngừng kinh doanh. |
| 4 | Tìm kiếm loại phòng | 1. Nhập mã, tên hoặc mô tả. 2. Xem loại phòng khớp. |
| 5 | Hiển thị danh sách loại phòng | 1. Chọn đang kinh doanh, đã ngừng hoặc tất cả. 2. Xem danh sách. |
| 6 | Xem chi tiết loại phòng | 1. Nhập mã loại. 2. Xem thông tin và các phòng thuộc loại. |
| 7 | Xem phòng theo loại | 1. Nhập mã loại. 2. Xem phòng, sức chứa, giá riêng và trạng thái khai thác. |
| 8 | Bảng giá loại phòng | Hiển thị các loại đang kinh doanh cùng sức chứa và giá cơ bản mỗi đêm. |
| 0 | Quay lại | Trở về menu chính hoặc menu quản lý phòng nơi vừa mở. |

## 9. Hàng đợi đặt phòng VIP

Chọn `3` tại menu chính, sau đó chọn `11`.

| Chọn | Chức năng | Các bước tuần tự |
|---|---|---|
| 1 | Thêm yêu cầu vào hàng đợi | 1. Nhập khách đang hoạt động. 2. Nhập ngày nhận/trả còn hiệu lực, số khách và mức ưu tiên 1–5 (1 cao nhất). 3. Nhập phòng mong muốn hoặc `0` cho cả tầng và số phòng để không cố định phòng. 4. Nhập yêu cầu đặc biệt. 5. Xem yêu cầu và xác nhận thêm. |
| 2 | Hiển thị hàng đợi | Hiển thị các yêu cầu Pending theo ưu tiên cao trước; cùng mức ưu tiên thì yêu cầu đến trước đứng trước. |
| 3 | Xử lý yêu cầu ưu tiên cao nhất | 1. Hệ thống lấy yêu cầu Pending theo thứ tự ưu tiên. 2. Yêu cầu hết hạn hoặc khách không còn hoạt động bị từ chối. 3. Tìm phòng phù hợp theo yêu cầu và sức chứa. 4. Nếu có phòng, xem giá/tổng tiền và xác nhận duyệt. 5. Hệ thống tạo booking Confirmed và đánh dấu yêu cầu Approved. Nếu chưa có phòng, yêu cầu vẫn được giữ Pending. |
| 4 | Hủy yêu cầu | 1. Nhập mã yêu cầu Pending. 2. Nhập lý do. 3. Xác nhận hủy; yêu cầu được lưu với trạng thái Cancelled. |
| 5 | Xem yêu cầu tiếp theo | Hiển thị yêu cầu Pending có thứ tự ưu tiên cao nhất mà chưa xử lý. |
| 0 | Quay lại | Trở về menu đặt phòng. |

## 10. Vệ sinh và bảo trì (chưa triển khai)

Mục `6` tại menu chính mở các lựa chọn dưới đây, nhưng hiện tại chúng chỉ là hàm khung: chọn mục sẽ chưa tạo/cập nhật dữ liệu nghiệp vụ.

| Chọn | Mục trong menu | Quy trình dự kiến |
|---|---|---|
| 1 | Tạo yêu cầu vệ sinh | Chọn phòng → nhập loại vệ sinh/ghi chú → xem yêu cầu → xác nhận tạo. |
| 2 | Cập nhật trạng thái vệ sinh | Chọn yêu cầu → xem trạng thái hiện tại → chọn trạng thái mới → xác nhận → cập nhật trạng thái phòng nếu phù hợp. |
| 3 | Danh sách phòng cần vệ sinh | Nhập điều kiện lọc → xem danh sách yêu cầu → chọn để xem chi tiết. |
| 4 | Lịch sử vệ sinh | Nhập điều kiện lọc → xem danh sách yêu cầu đã xử lý → xem chi tiết. |
| 5 | Tạo yêu cầu bảo trì | Chọn phòng → nhập nội dung, mức ưu tiên và mô tả sự cố → xem yêu cầu → xác nhận tạo. |
| 6 | Cập nhật tiến độ bảo trì | Chọn yêu cầu → xem trạng thái → chọn trạng thái mới → nhập ghi chú/kết quả → xác nhận → cập nhật trạng thái phòng nếu hoàn tất. |
| 7 | Chi tiết yêu cầu bảo trì | Chọn yêu cầu hoặc tìm theo tiêu chí → xem nội dung, trạng thái, lịch sử và kết quả xử lý. |
| 8 | Danh sách phòng đang bảo trì | Chọn yêu cầu hoặc điều kiện lọc → xem phòng và yêu cầu bảo trì tương ứng. |
| 9 | Lịch sử bảo trì | Nhập điều kiện lọc → xem yêu cầu bảo trì đã xử lý và chi tiết. |
| 10 | Hủy yêu cầu bảo trì | Chọn yêu cầu → kiểm tra trạng thái → nhập lý do → xác nhận hủy. |

## 11. Các menu không hiển thị

- **Dịch vụ**, **thống kê/báo cáo** và **undo** không được nối vào menu chính ở phiên bản hiện tại.
- **Vệ sinh/bảo trì** vẫn hiện trên menu chính nhưng các chức năng chưa được triển khai; các bước trong mục 10 chỉ mô tả quy trình dự kiến.
