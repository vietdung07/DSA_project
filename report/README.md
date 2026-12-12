# Báo cáo Đồ án Cấu trúc Dữ liệu và Giải thuật (LaTeX)

Thư mục này chứa toàn bộ mã nguồn LaTeX, hình vẽ TikZ/PGFPlots, bảng biểu, chương trình kiểm thử/đo hiệu năng độc lập và bản PDF biên dịch hoàn chỉnh cho đề tài:

**XÂY DỰNG HỆ THỐNG QUẢN LÝ KHÁCH SẠN MỘT CƠ SỞ BẰNG C++ (`DSA_project`)**

## 1. Cấu trúc thư mục

```text
report/
├── main.tex                     # Tệp LaTeX gốc điều phối tài liệu
├── preamble.tex                 # Cấu hình HARS 1.0 (font, lề, heading, caption, biblatex)
├── references.bib               # Danh mục tài liệu tham khảo (BibLaTeX / IEEE)
├── survey_notes.md              # Ghi chú khảo sát mã nguồn và quy chuẩn trình bày
├── README.md                    # Hướng dẫn biên dịch và ghi nhận quyết định định dạng
├── chapters/
│   ├── cover.tex                # Trang bìa khung đôi ĐHBKHN (kèm placeholder thông tin nhóm)
│   ├── chapter1.tex             # Chương 1: Giới thiệu bài toán và giải pháp
│   ├── chapter2.tex             # Chương 2: Thiết kế và cài đặt các cấu trúc dữ liệu
│   ├── chapter3.tex             # Chương 3: Phân tích độ phức tạp các thuật toán
│   ├── chapter4.tex             # Chương 4: Kiểm thử và đánh giá kết quả
│   └── conclusion.tex           # Kết luận và hướng phát triển
├── figures/
│   ├── hust_logo.png            # Logo Đại học Bách khoa Hà Nội
│   ├── system_architecture.tex  # Sơ đồ kiến trúc 4 tầng (TikZ)
│   ├── dsa_diagrams.tex         # Sơ đồ chuyển đổi SingleLinkedList -> PriorityQueue (TikZ)
│   └── perf_charts.tex          # Biểu đồ hiệu năng thực nghiệm (PGFPlots)
├── tables/
│   ├── complexity_dsa.tex       # Bảng tổng hợp độ phức tạp 3 CTDL cốt lõi
│   └── complexity_menu.tex      # Bảng tổng hợp độ phức tạp 8 chức năng menu chính
├── tests/
│   ├── test_suite.cpp           # Chương trình kiểm thử CTDL, nghiệp vụ và toàn vẹn dữ liệu
│   ├── benchmark_dsa.cpp        # Chương trình đo hiệu năng thực nghiệm (D1–D4)
│   ├── bench_avl.csv            # Dữ liệu đo AvlTree vs std::set
│   ├── bench_pq.csv             # Dữ liệu đo PriorityQueue (AVL) vs std::priority_queue
│   └── bench_lists.csv          # Dữ liệu đo SingleLinkedList
└── build/
    └── main.pdf                 # Bản PDF hoàn chỉnh sau biên dịch
```

## 2. Hướng dẫn biên dịch PDF

Yêu cầu công cụ: **XeLaTeX** (TeX Live hoặc MiKTeX), **Biber**, và bộ font hệ thống `Times New Roman`, `Arial`, `Consolas`.

Chạy các lệnh sau từ thư mục `report/` (PowerShell trên Windows):

```powershell
cd report
xelatex -interaction=nonstopmode -aux-directory=build -output-directory=build main.tex
biber --output-directory=build build/main
xelatex -interaction=nonstopmode -aux-directory=build -output-directory=build main.tex
xelatex -interaction=nonstopmode -aux-directory=build -output-directory=build main.tex
```

*(Lưu ý: với TeX Live không có cờ `-aux-directory`, bỏ `-aux-directory=build` và chỉ giữ `-output-directory=build`.)*

File đầu ra nằm tại `report/build/main.pdf`. Toàn bộ tệp trung gian (`.aux`, `.bbl`, `.bcf`, `.log`, `.toc`, `.lof`, `.lot`, `.out`) đều được cô lập trong `report/build/`, không làm bẩn thư mục gốc repository.

## 3. Hướng dẫn chạy lại kiểm thử và benchmark (tùy chọn)

Chạy từ thư mục gốc repository (`d:\project`):

```powershell
# Biên dịch và chạy bộ kiểm thử (9/9 ca: CTDL, nghiệp vụ, toàn vẹn dữ liệu)
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude report/tests/test_suite.cpp `
    src/BookingManagement.cpp src/CustomerManagement.cpp src/InvoiceAndPayment.cpp `
    src/RoomManagement.cpp src/RoomTypeManagement.cpp src/StayManagement.cpp `
    src/Storage.cpp src/VIPBookingQueue.cpp -o report/build/test_suite.exe
.\report\build\test_suite.exe

# Biên dịch và chạy lại benchmark tạo các tệp CSV trong report/tests/
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude report/tests/benchmark_dsa.cpp -o report/build/benchmark_dsa.exe
.\report\build\benchmark_dsa.exe
```

## 4. Ghi nhận xử lý khác biệt giữa tài liệu định dạng tham chiếu

Hai tài liệu định dạng được cung cấp (`setting.tex` + ảnh mẫu trang bìa ĐHBKHN và bộ quy chuẩn `HARS 1.0`) có một số điểm khác nhau; báo cáo áp dụng phương án phù hợp nhất cho báo cáo đồ án học phần bằng XeLaTeX như sau:

| Hạng mục | `setting.tex` (mẫu `article`/`pdflatex`) | `HARS 1.0` (đề xuất báo cáo BTL HUST) | Quyết định áp dụng |
|---|---|---|---|
| Trình biên dịch & Font | `pdflatex` + `mathptmx` + `T5` | **XeLaTeX** + `fontspec` (`Times New Roman` 13 pt, `Arial`, `Consolas`) | Dùng **XeLaTeX** (`fontspec` + `polyglossia` tiếng Việt) để nhúng trực tiếp Times New Roman 13 pt đúng chuẩn tiếng Việt. |
| Document class | `article` (dùng `\section` làm Chương) | **`report`** (`12pt` + `\fontsize{13}{15}`) | Dùng **`report`** để đánh số Hình/Bảng/Phương trình theo chương (`Hình 1.1`, `Bảng 2.1`) và tách trang chương gọn gàng. |
| Lề trang A4 | 2,0 cm đều 4 cạnh | **Trái 3,5 cm; phải/trên/dưới 2,5 cm** | Áp dụng **3,5 / 2,5 / 2,5 / 2,5 cm** theo HARS 1.0 (chừa gáy đóng quyển chuẩn BTL HUST). |
| Đoạn văn | `baselinestretch=1.2`, `parindent=1cm`, `parskip=6pt` | **`setstretch{1.15}`, `parindent=0pt`, `parskip=6pt`** | Áp dụng **HARS 1.0** để tránh vừa thụt lề 1 cm vừa cách đoạn 6 pt gây rời rạc trang. |
| Trang bìa | Khung đôi TikZ + logo ĐHBKHN (theo ảnh mẫu) | Đủ trường trường/khoa/học phần/đề tài/GVHD/SV/nhóm/năm học | Kết hợp khung đôi TikZ + logo ĐHBKHN từ ảnh mẫu với đầy đủ trường thông tin và placeholder rõ ràng cho các thông tin chưa cung cấp. |
| Trích dẫn | Chưa khai báo | **`biblatex` + `biber`**, `style=ieee`, `sorting=none` | Áp dụng **BibLaTeX + Biber (IEEE)** theo HARS 1.0. |
