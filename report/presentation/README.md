# Bài thuyết trình Đồ án Cấu trúc Dữ liệu và Giải thuật

**Đề tài:** Xây dựng Hệ thống Quản lý Khách sạn một cơ sở bằng C++ (`DSA_project`)  
**Học phần:** Cấu trúc dữ liệu và Giải thuật — Khoa Toán - Tin, Đại học Bách khoa Hà Nội  
**Giảng viên hướng dẫn:** Đặng Hữu Tú  
**Nhóm thực hiện:** Nhóm 3

| Thành viên | Mã số sinh viên |
|---|---:|
| Nguyễn Bá Việt Dũng | 202518596 |
| Nguyễn Nhật Nguyên | 202518680 |
| Ngô Thắng Nhật Minh | 202518664 |
| Đàm Đức Hải | 202518608 |

---

## 1. Cấu trúc thư mục

```text
report/presentation/
├── main.pptx                      # Bài thuyết trình PowerPoint hoàn chỉnh (22 slide)
├── README.md                      # Tài liệu hướng dẫn cấu trúc, chỉnh sửa và tái tạo
├── assets/
│   ├── hust_lockup.png            # Logo ngang ĐHBKHN trích từ template chính thức
│   └── hust_crest.png             # Huy hiệu ĐHBKHN
├── source/
│   └── build_presentation.py      # Mã nguồn Python sinh trực tiếp main.pptx từ template HUST
└── validation/
    ├── main_preview.pdf           # Bản PDF xuất trực tiếp từ Microsoft PowerPoint
    ├── validate_pptx.py           # Script kiểm định cấu trúc, ghi chú và phạm vi nội dung
    ├── validation_report.txt      # Báo cáo kết quả kiểm định tự động
    └── slides/
        └── slide-01.png .. slide-22.png  # Ảnh render toàn bộ 22 slide để kiểm tra trực quan
```

---

## 2. Cơ sở thiết kế và khả năng chỉnh sửa

- **Tái sử dụng trực tiếp PowerPoint Template HUST (`4:3`, `10.0" × 7.5"`):** Kế thừa trực tiếp Slide Master, Theme và 4 Slide Layout chính thức từ file template được cung cấp (`1_Title and Content` cho trang bìa, `1_Title Only` cho Agenda & Kết luận, `2_Comparison` 2 thanh Crimson/Amber cho slide nội dung chuẩn, `2_Blank` thanh Amber mảnh cho slide sơ đồ/bảng/biểu đồ rộng, và `1_Content with Caption` cho slide Cảm ơn / Q&A).
- **100% thành phần có thể chỉnh sửa trong PowerPoint:**
  - Toàn bộ văn bản sử dụng font `Calibri` và `Consolas` (hiển thị đầy đủ tiếng Việt), không phẳng hóa slide thành ảnh.
  - Toàn bộ sơ đồ (kiến trúc 4 tầng, vòng đời 5 bước, chuyển đổi `SingleLinkedList → PriorityQueue`, chuỗi `SingleLinkedList`, cây `AvlTree<Room>`, cây AVL nội bộ của `PriorityQueue` kèm `topNode`, phân rã `T₁..T₄`) được dựng bằng shape và đường nối gốc của PowerPoint.
  - Toàn bộ 9 bảng dữ liệu là bảng PowerPoint gốc.
  - Toàn bộ 3 biểu đồ hiệu năng trên Slide 19–20 là **biểu đồ PowerPoint gốc (`XY Scatter with Lines`)** đọc trực tiếp từ `report/tests/bench_{avl,pq,lists}.csv`, có thể bấm chuột phải → *Edit Data* trong PowerPoint để cập nhật số liệu.
  - Toàn bộ 22 slide đều kèm **Speaker Notes** hướng dẫn thuyết trình chi tiết.

---

## 3. Cấu trúc 22 slide

| Phần | Slide | Nội dung trọng tâm |
|---|---:|---|
| Mở đầu & Giới thiệu | 1–4 | Trang bìa HUST, Agenda, Bối cảnh & 3 thách thức kỹ thuật, Phạm vi 6 nhóm nghiệp vụ |
| Chương 1: Bài toán & Giải pháp | 5–7 | Kiến trúc 4 tầng, Luồng nghiệp vụ 5 bước & lưu trữ 8 tệp, Tách biệt CTDL lưu trữ vs xử lý |
| Chương 2: 3 CTDL tự cài đặt | 8–12 | Tổng quan Template/OOP/Rule of Five, `SingleLinkedList<T>`, `AvlTree<T>`, `PriorityQueue<T, Compare>` (AVL nội bộ + `topNode`), Bảng tổng hợp |
| Chương 3: Phân tích độ phức tạp | 13–17 | Quy ước & 7 hàm hỗ trợ (không phân tích Save/Load), `CheckRoomAvailability` & `CreateBooking`, `ProcessHighestPriorityRequest`, `CheckIn/CheckOut/RecordPayment`, Bảng 8 chức năng & 2 điểm nghẽn |
| Chương 4: Kiểm thử & Kết quả | 18–20 | Môi trường & 9/9 ca kiểm thử PASS (`test_suite.cpp`), Biểu đồ hiệu năng `AvlTree` & `PriorityQueue` (tới 100k), Biểu đồ `SingleLinkedList` & đối chiếu lý thuyết Big-O |
| Kết luận & Q&A | 21–22 | Kết quả đạt được, 3 hạn chế & hướng cải tiến có căn cứ, Slide Cảm ơn / Q&A |

---

## 4. Cách chỉnh sửa và tái tạo

1. **Chỉnh sửa trực tiếp:** Mở `report/presentation/main.pptx` bằng Microsoft PowerPoint (hoặc LibreOffice Impress) và chỉnh sửa chữ, bảng, shape sơ đồ, dữ liệu biểu đồ hoặc Speaker Notes trực tiếp.
2. **Tái tạo tự động từ mã nguồn:**
   ```powershell
   python report/presentation/source/build_presentation.py --template <path_to_hust_template.pptx> --output report/presentation/main.pptx
   python report/presentation/validation/validate_pptx.py
   ```
   Yêu cầu gói Python: `python-pptx`, `lxml`.
