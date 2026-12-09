# Bo du lieu chay thu thu cong

Bo fixture nay doc lap voi `data/` goc, dung de chay thu cac chuc nang khach hang, loai phong, phong, booking, stay, hoa don/thanh toan va VIP. Khong ghi du lieu vao `data/` hien tai.

## Chay chuong trinh

Tu thu muc goc repo, tren PowerShell:

```powershell
Push-Location manual_test_data
..\build\DSA_project.exe
Pop-Location
```

Chuong trinh doc va luu tai `manual_test_data\data\` vi working directory la `manual_test_data`. Sau moi thao tac thay doi, fixture se duoc cap nhat. Truoc lan chay dau tien, tao ban sao de reset:

```powershell
Copy-Item .\data .\data-backup -Recurse
```

Sau khi test, reset fixture bang:

```powershell
Copy-Item .\data-backup\* .\data -Force
```

## Du lieu san co

- Khach: `C001` (An), `C002` (Binh), `C003` (Chi), `C004` (Dung).
- Loai phong: `RT-ST` (Standard, 2 khach, 500.000/dem), `RT-DX` (Deluxe, 3 khach, 1.000.000/dem).
- Phong:
  - `1-101`: co booking/stay/hoa don lich su.
  - `1-102`: booking `BK-CHECKIN-01` da xac nhan, check-in hom nay.
  - `1-103`: stay `ST-OVERSTAY-01` dang mo, phong dang Occupied.
  - `1-104`: Deluxe trong, dung thu chuyen phong.
  - `2-201`: booking `BK-NOSHOW-01` da xac nhan, check-in hom nay.
  - `2-202`: booking `BK-PENDING-01` dang cho xac nhan.
  - `BK-DUP-CHECKIN-01` la booking co chu y trung lich voi stay dang mo `ST-OVERSTAY-01`; dung de thu check-in vao phong dang Occupied. Day la xung dot mau, khong phai du lieu nghiep vu nen giu lai.
- `ST-CREATE-01` la stay lich su da checkout nhung chua co hoa don, dung thu tao hoa don thu cong.
- `VIP-TEST-01` la VIP request uu tien cao, ngay o tuong lai.

Ngay booking mau dang neo theo ngay `2026-12-10`. Neu chay vao ngay khac, sua cac ngay trong booking/VIP tuong ung thanh ngay hom nay hoac ngay tuong lai; khong can sua ngay cua booking/stay lich su.

## Kich ban goi y

Moi thao tac se dung lai menu sau khi bam phim bat ky o loi nhac `Press any key...`; tren terminal Windows, nhan Enter. Thoat menu con bang `0`.

### 1. Khach hang

Vao `1. QUAN LY KHACH HANG`:

- Them khach: chon `1`, nhap dinh danh `ID-NEW-01`, ten `Test Guest`, dien thoai `0900000001`, email `guest@example.test`, dia chi `Test Address`, xac nhan `y`.
- Sua thong tin: chon `2`, tim `C004`, chon truong `1`, nhap ten moi `Dung Updated`, xac nhan `y`.
- Tim kiem: chon `4`, nhap `Chi`.
- Danh sach/chi tiet: chon `5`, filter `0`; chon `6`, ma `C001`.
- Lich su giao dich/dat phong/luu tru: chon `7`, `8`, `9`, nhap `C001`.
- Ngung khach moi tao: chon `3`, nhap ID duoc sinh cho `ID-NEW-01`, xac nhan `y`. Khong ngung `C001`-`C004` vi dang co lich su hoac booking.

### 2. Loai phong va phong

Vao `7. QUAN LY LOAI PHONG` (hoac menu con `Phong`):

- Liet ke/tim/chi tiet/bang gia: chon `5` (filter `0`), `4` (`Standard`), `6` (`RT-ST`), `8`.
- Them loai de thu deactivate: chon `1`, ten `Economy Test`, suc chua `2`, gia `300000`, mo ta `Manual test`; xac nhan `y`. Sau do chon `2` de sua, `3` de ngung loai chua gan phong.
- Xem phong theo loai: chon `7`, nhap `RT-ST`.

Vao `2. QUAN LY PHONG`:

- Xem danh sach/chi tiet/tim: chon `5` filter `0`, `6` nhap tang `1` phong `103`, `4` nhap `1-104`.
- Kiem tra kha dung: chon `7`, nhap ngay nhan/tra, loai `RT-DX`, suc chua `2`.
- Lich su phong: chon `8`, nhap `1`, `101`, khoang ngay `2026-12-01` den `2026-12-10`.
- Doi trang thai phong trong: chon `9`, nhap `1`, `104`, chon `2` (Cleaning), xac nhan `y`; lap lai va chon `1` de tra ve Available. Thu chon `1-103` khi dang Occupied de xac nhan khong the cho phong co khach thanh Available/bao tri.
- Them/sua/ngung phong: chon `1`, tang `3`, so `301`, loai `RT-ST`, suc chua `2`, gia rieng `0`, mo ta `Manual room`; chon `2` de cap nhat mo ta; chon `3` thu ngung phong `2-202` (bi chan boi booking dang cho). Phong moi khong duoc trung cap tang/so phong da co.
- Giam suc chua cua phong co booking lich su: chon `2`, phong `1-101`, truong `2`, nhap `1`; xac nhan. Du lieu van phai nap lai duoc vi booking da hoan tat.

### 3. Booking va hang doi VIP

Vao `3. QUAN LY DAT PHONG`:

- Liet ke/tra cuu: `6`, `5` voi tu khoa `C002`, `7` voi `BK-PENDING-01`.
- Kiem tra phong trong: `8`, nhap khoang ngay `2026-12-20` den `2026-12-22`, suc chua `2`.
- Tao booking moi: chon `1`, khach `C001`, ngay `2026-12-25` den `2026-12-27`, so khach `2`, chon phong `2-201`, xac nhan. Booking moi se co trang thai cho xac nhan.
- Cap nhat va xac nhan booking cho: `2`, ma `BK-PENDING-01`, nhap ngay moi `2026-12-16` den `2026-12-18`, so khach `1`, chon phong `2-202`, xac nhan `y`; sau do `3` de xac nhan booking.
- Ghi coc: chon `9`, ma `BK-CHECKIN-01`, nhap `200000`.
- Huy booking: tao mot booking khac bang muc `1` (dung phong `1-101`, ngay `2026-12-25` den `2026-12-27`) roi chon `4`, nhap ma vua tao, ly do `Manual cancellation`, xac nhan.
- No-show: chon `10`, ma `BK-NOSHOW-01`, xac nhan `y`.
- Thu tao booking bi trung lich: tao booking vao `1-102` trong ngay `2026-12-10` den `2026-12-11`; phong da bi booking `BK-CHECKIN-01` chiem lich nen thao tac phai tu choi.

Hang doi VIP nam trong menu dat phong, muc `11`:

- Xem hang doi/yeu cau tiep theo: chon `2` hoac `5`.
- Them request: chon `1`, khach `C004`, ngay `2026-12-20` den `2026-12-22`, so khach `2`, uu tien `1`, tang `0`, so phong `0`, yeu cau `Test VIP`, xac nhan `y`.
- Xu ly request uu tien cao nhat: chon `3`, xac nhan tao booking `y`; kiem tra danh sach booking.
- Huy request: tao request khac va dung muc `4` voi ma request vua sinh.

### 4. Luu tru

Vao `4. QUAN LY LUU TRU`:

- Xem stay hien tai va lich su: chon `9`; chon `10` voi `C002`; chon `7` voi `ST-OVERSTAY-01`.
- Chuyen stay qua phong trong: chon `4`, ma `ST-OVERSTAY-01`, phong moi tang `1`, so `104`, xac nhan.
- De thu chuyen vao phong dang co stay khac: check-in `BK-CHECKIN-01` truoc, roi chon `4`, stay `ST-OVERSTAY-01`, chuyen den `1-102`; thao tac phai bi chan. Sau do thu chuyen den `1-104` de kiem tra truong hop hop le.
- Gia han: chon `3`, cung stay, nhap ngay checkout moi `2026-12-12`, xac nhan.
- Them/cap nhat khach: chon `5`, stay `ST-OVERSTAY-01`, khach `C004`; chon `6` de thay khach `C004` bang `C001`.
- Check-in booking hom nay: chon `1`, ma `BK-CHECKIN-01`, so khach `2`, khach thu hai `C004`, xac nhan.
- Check-in vao phong da co stay: chon `1`, ma `BK-DUP-CHECKIN-01`; phai bi chan vi phong `1-103` dang Occupied boi `ST-OVERSTAY-01`.
- Check-in booking no-show fixture truoc khi danh dau no-show: `BK-NOSHOW-01` co the check-in binh thuong vao `2-201`. Chi chon mot trong hai thao tac check-in/no-show cho booking nay; reset fixture neu muon thu ca hai.
- Check-out cung ngay: ngay sau khi check-in `BK-CHECKIN-01`, chon `2`, ma stay vua hien ra. He thong tinh toi thieu mot dem, tao hoa don va ghi nhan tien coc.
- Check-out stay dang mo: chon `2`, ma `ST-OVERSTAY-01`; he thong tinh tien den ngay checkout va dong stay. Lam viec nay sau khi da thu cac kich ban gia han/chuyen phong.

### 5. Hoa don va thanh toan

Vao `5. HOA DON VA THANH TOAN`:

- Tao invoice thu cong: chon `1`, stay `ST-CREATE-01`, giam gia `0`, thue/phu thu `0`, xac nhan `y`.
- Tim/danh sach/chi tiet: chon `3` voi `INV-HIST-01`, `4` filter `0`, `2` ma `INV-HIST-01`.
- Sua invoice chua thanh toan: dung invoice vua tao, chon `5`, nhap giam gia `50000`, thue `0`, xac nhan.
- Thanh toan: chon `6`, ma invoice vua tao, nhap so tien bang tong invoice, phuong thuc `Tien mat`, tham chieu `MANUAL-001`, xac nhan.
- Lich su/giao dich: chon `7` voi ma invoice; chon `9` voi ma payment vua duoc in ra.
- Hoan tien: chon `8`, ma payment goc, so tien nho hon hoac bang so tien giao dich, phuong thuc `Tien mat`, ly do `Manual refund`, tham chieu `REF-001`, xac nhan.
- Invoice/transaction lich su ban dau: `INV-HIST-01`, `PAY-HIST-01`. Hay thu thanh toan hoa don da Paid de xac nhan he thong chan thanh toan trung.

## Pham vi

Services, undo, cleaning, maintenance va statistics chua nam trong bo test nay. Day la cac nhom da duoc tam thoi loai tru khoi pham vi trien khai.
