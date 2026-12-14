
#include <iostream>
#include <limits>
#include <cstddef>
#include <cstdlib>
#include <string>
#include "ui/menu.hpp"
#include "data/SharedData.hpp"
#include "data/Storage.hpp"
#include "function/CustomerManagement.hpp"
#include "function/RoomManagement.hpp"
#include "function/BookingManagement.hpp"
#include "function/StayManagement.hpp"
// #include "function/ServiceManagement.hpp"
#include "function/InvoiceAndPayment.hpp"
#include "function/MaintenanceManagement.hpp"
#include "function/StatisticsAndReports.hpp"
#include "function/RoomTypeManagement.hpp"
#include "function/VIPBookingQueue.hpp"
// #include "function/UndoOperation.hpp"

using namespace std;

namespace
{
    void FinishMenuAction(bool saveData)
    {
        if (saveData)
        {
            hotel::storage::Storage storage;
            std::string error;
            if (!storage.Save(hotel::data::GetSharedData(), error))
                std::cerr << "\nLoi luu du lieu: " << error << '\n';
            else
                std::cout << "\nDu lieu da duoc luu.\n";
        }
        system("pause");
    }
}

void MainMenu()
{
    int choice;

    do
    {
        system("cls"); // Xoa man hinh console (Windows)

        cout << "\n";
        cout << "====================================================\n";
        cout << "             HE THONG QUAN LY KHACH SAN             \n";
        cout << "====================================================\n";

        cout << "  1. QUAN LY KHACH HANG\n";
        cout << "  2. QUAN LY PHONG\n";
        cout << "  3. QUAN LY DAT PHONG\n";
        cout << "  4. QUAN LY LUU TRU\n";
        // cout << "  5. QUAN LY DICH VU\n";
        cout << "  5. HOA DON VA THANH TOAN\n";
        cout << "  6. VE SINH VA BAO TRI\n";
        // cout << "  7. THONG KE VA BAO CAO\n";
        cout << "  7. QUAN LY LOAI PHONG\n";

        cout << "----------------------------------------------------\n";
        cout << "  0. THOAT CHUONG TRINH\n";
        cout << "====================================================\n";

        cout << "\n  Lua chon cua ban: ";

        // Kiem tra du lieu dau vao
        if (!(cin >> choice))
        {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');

            cout << "\n  Lua chon khong hop le!";
            system("pause");
            continue;
        }

        switch (choice)
        {
        case 1:
            CustomerManagementMenu();
            break;

        case 2:
            RoomManagementMenu();
            break;

        case 3:
            BookingManagementMenu();
            break;

        case 4:
            StayManagementMenu();
            break;

        // case 5:
        //     ServiceManagementMenu();
        //     break;

        case 5:
            InvoiceAndPaymentMenu();
            break;

        case 6:
            MaintenanceManagementMenu();
            break;

        // case 7:
        //     StatisticsAndReportsMenu();
        //     break;

        case 7:
            RoomTypeManagementMenu();
            break;

        case 0:
            cout << "\n  Dang thoat chuong trinh...\n";
            return;

        default:
            cout << "\n  Lua chon khong ton tai!";
            system("pause");
            break;
        }

    } while (true);
}

// ============================================================
//                  CAC HAM HO TRO GIAO DIEN
// ============================================================

void DisplayMenu(const string &title, const char *const options[], std::size_t optionCount)
{
    system("cls");

    cout << "\n";
    cout << "============================================================\n";
    cout << "                 " << title << "\n";
    cout << "============================================================\n";

    for (std::size_t index = 0; index < optionCount; ++index)
    {
        cout << "  " << options[index] << '\n';
    }

    cout << "------------------------------------------------------------\n";
}

int ReadMenuChoice()
{
    int choice;

    cout << "\n  Lua chon cua ban: ";

    if (!(cin >> choice))
    {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        cout << "\n  Lua chon khong hop le!";

        return -1;
    }

    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    return choice;
}

// ============================================================
//                  1. QUAN LY KHACH HANG
// ============================================================

void CustomerManagementMenu()
{
    int choice;

    do
    {
        const char *options[] = {
            "1. Them khach hang",
            "2. Cap nhat thong tin khach hang",
            "3. Xoa / Ngung hoat dong khach hang",
            "4. Tim kiem khach hang",
            "5. Hien thi danh sach khach hang",
            "6. Xem chi tiet khach hang",
            "7. Xem lich su giao dich khach hang",
            "8. Xem lich su dat phong",
            "9. Xem lich su luu tru",
            "10. Kich hoat lai khach hang",
            "0. Quay lai"};
        DisplayMenu("QUAN LY KHACH HANG", options, sizeof(options) / sizeof(options[0]));

        choice = ReadMenuChoice();

        switch (choice)
        {
        case 1:
            AddCustomer();
            break;

        case 2:
            UpdateCustomer();
            break;

        case 3:
            DeactivateCustomer();
            break;

        case 4:
            SearchCustomer();
            break;

        case 5:
            DisplayCustomerList();
            break;

        case 6:
            ViewCustomerDetails();
            break;

        case 7:
            ViewCustomerTransactionHistory();
            break;

        case 8:
            ViewCustomerBookingHistory();
            break;

        case 9:
            ViewCustomerStayHistory();
            break;

        case 10:
            ReactivateCustomer();
            break;

        case 0:
            return;

        default:
            cout << "\n  Lua chon khong ton tai!";
        }
        if (choice != 0)
            FinishMenuAction(choice != -1 &&
                             (choice == 1 || choice == 2 || choice == 3 || choice == 6 ||
                              choice == 10));
    } while (true);
}

// ============================================================
//                  2. QUAN LY PHONG
// ============================================================

void RoomManagementMenu()
{
    int choice;

    do
    {
        const char *options[] = {
            "1. Them phong",
            "2. Cap nhat thong tin phong",
            "3. Xoa / Ngung khai thac phong",
            "4. Tim kiem phong",
            "5. Hien thi danh sach phong",
            "6. Xem chi tiet phong",
            "7. Kiem tra tinh trang phong",
            "8. Xem lich su su dung phong",
            "9. Cap nhat trang thai van hanh phong",
            "10. Quan ly loai phong",
            "0. Quay lai"};
        DisplayMenu("QUAN LY PHONG", options, sizeof(options) / sizeof(options[0]));

        choice = ReadMenuChoice();

        switch (choice)
        {
        case 1:
            AddRoom();
            break;

        case 2:
            UpdateRoom();
            break;

        case 3:
            DeactivateRoom();
            break;

        case 4:
            SearchRoom();
            break;

        case 5:
            DisplayRoomList();
            break;

        case 6:
            ViewRoomDetails();
            break;

        case 7:
            CheckRoomStatus();
            break;

        case 8:
            ViewRoomUsageHistory();
            break;

        case 9:
            UpdateRoomOperationStatus();
            break;

        case 10:
            RoomTypeManagementMenu();
            break;

        case 0:
            return;

        default:
            cout << "\n  Lua chon khong ton tai!";
        }
        if (choice != 0 && choice != 10)
            FinishMenuAction(choice != -1 &&
                             (choice == 1 || choice == 2 || choice == 3 || choice == 9));

    } while (true);
}

// ============================================================
//                  3. QUAN LY DAT PHONG
// ============================================================

void BookingManagementMenu()
{
    int choice;

    do
    {
        const char *options[] = {
            "1. Tao dat phong moi",
            "2. Cap nhat thong tin dat phong",
            "3. Xac nhan dat phong",
            "4. Huy dat phong",
            "5. Tim kiem dat phong",
            "6. Hien thi danh sach dat phong",
            "7. Xem chi tiet dat phong",
            "8. Kiem tra phong trong",
            "9. Ghi nhan tien dat coc",
            "10. Ghi nhan khach khong den (No-show)",
            "11. Hang doi dat phong VIP",
            "0. Quay lai"};
        DisplayMenu("QUAN LY DAT PHONG", options, sizeof(options) / sizeof(options[0]));

        choice = ReadMenuChoice();

        switch (choice)
        {
        case 1:
            CreateBooking();
            break;

        case 2:
            UpdateBooking();
            break;

        case 3:
            ConfirmBooking();
            break;

        case 4:
            CancelBooking();
            break;

        case 5:
            SearchBooking();
            break;

        case 6:
            DisplayBookingList();
            break;

        case 7:
            ViewBookingDetails();
            break;

        case 8:
            CheckRoomAvailability();
            break;

        case 9:
            RecordDeposit();
            break;

        case 10:
            RecordNoShow();
            break;

        case 11:
            VIPBookingQueueMenu();
            break;

        case 0:
            return;

        default:
            cout << "\n  Lua chon khong ton tai!";
        }
        if (choice != 0 && choice != 11)
            FinishMenuAction(choice != -1 &&
                             (choice == 1 || choice == 2 || choice == 3 || choice == 4 ||
                              choice == 9 || choice == 10));

    } while (true);
}

// ============================================================
//                  4. QUAN LY LUU TRU
// ============================================================

void StayManagementMenu()
{
    int choice;

    do
    {
        const char *options[] = {
            "1. Check-in",
            "2. Check-out",
            "3. Gia han luu tru",
            "4. Chuyen phong",
            "5. Them khach luu tru",
            "6. Cap nhat thong tin khach luu tru",
            "7. Xem chi tiet luu tru",
            "8. Tim kiem luu tru",
            "9. Hien thi danh sach khach dang luu tru",
            "10. Xem lich su luu tru",
            "0. Quay lai"};
        DisplayMenu("QUAN LY LUU TRU", options, sizeof(options) / sizeof(options[0]));

        choice = ReadMenuChoice();

        switch (choice)
        {
        case 1:
            CheckIn();
            break;

        case 2:
            CheckOut();
            break;

        case 3:
            ExtendStay();
            break;

        case 4:
            TransferRoom();
            break;

        case 5:
            AddGuestToStay();
            break;

        case 6:
            UpdateStayGuest();
            break;

        case 7:
            ViewStayDetails();
            break;

        case 8:
            SearchStay();
            break;

        case 9:
            DisplayCurrentStayList();
            break;

        case 10:
            ViewStayHistory();
            break;

        case 0:
            return;

        default:
            cout << "\n  Lua chon khong ton tai!";
        }
        if (choice != 0)
            FinishMenuAction(choice != -1 && choice >= 1 && choice <= 6);

    } while (true);
}

// ============================================================
//                  5. QUAN LY DICH VU
// ============================================================

// void ServiceManagementMenu()
// {
//     int choice;

//     do
//     {
//         DisplayMenu("QUAN LY DICH VU",
//                     {"1. Them dich vu",
//                      "2. Cap nhat thong tin dich vu",
//                      "3. Ngung kinh doanh dich vu",
//                      "4. Tim kiem dich vu",
//                      "5. Hien thi danh sach dich vu",
//                      "6. Xem chi tiet dich vu",
//                      "7. Ghi nhan su dung dich vu",
//                      "8. Cap nhat phieu su dung dich vu",
//                      "9. Huy ghi nhan su dung dich vu",
//                      "10. Xem lich su su dung dich vu",
//                      "0. Quay lai"});

//         choice = ReadMenuChoice();

//         switch (choice)
//         {
//         case 1:
//             AddService();
//             break;

//         case 2:
//             UpdateService();
//             break;

//         case 3:
//             DeactivateService();
//             break;

//         case 4:
//             SearchService();
//             break;

//         case 5:
//             DisplayServiceList();
//             break;

//         case 6:
//             ViewServiceDetails();
//             break;

//         case 7:
//             RecordServiceUsage();
//             break;

//         case 8:
//             UpdateServiceUsage();
//             break;

//         case 9:
//             CancelServiceUsage();
//             break;

//         case 10:
//             ViewServiceUsageHistory();
//             break;

//         case 0:
//             return;

//         default:
//             cout << "\n  Lua chon khong ton tai!";
//             system("pause");
//         }

//     } while (true);
// }

// ============================================================
//                  6. HOA DON VA THANH TOAN
// ============================================================

void InvoiceAndPaymentMenu()
{
    int choice;

    do
    {
        const char *options[] = {
            "1. Tao hoa don",
            "2. Xem chi tiet hoa don",
            "3. Tim kiem hoa don",
            "4. Hien thi danh sach hoa don",
            "5. Cap nhat hoa don",
            "6. Ghi nhan thanh toan",
            "7. Xem lich su thanh toan",
            "8. Hoan tien",
            "9. Xem chi tiet giao dich thanh toan",
            "0. Quay lai"};
        DisplayMenu("HOA DON VA THANH TOAN", options, sizeof(options) / sizeof(options[0]));

        choice = ReadMenuChoice();

        switch (choice)
        {
        case 1:
            CreateInvoice();
            break;

        case 2:
            ViewInvoiceDetails();
            break;

        case 3:
            SearchInvoice();
            break;

        case 4:
            DisplayInvoiceList();
            break;

        case 5:
            UpdateInvoice();
            break;

        case 6:
            RecordPayment();
            break;

        case 7:
            ViewPaymentHistory();
            break;

        case 8:
            RefundPayment();
            break;

        case 9:
            ViewPaymentTransactionDetails();
            break;

        case 0:
            return;

        default:
            cout << "\n  Lua chon khong ton tai!";
        }
        if (choice != 0)
            FinishMenuAction(choice != -1 &&
                             (choice == 1 || choice == 5 || choice == 6 || choice == 8));

    } while (true);
}

// ============================================================
//                  7. VE SINH VA BAO TRI
// ============================================================

void MaintenanceManagementMenu()
{
    int choice;

    do
    {
        const char *options[] = {
            "1. Tao yeu cau ve sinh",
            "2. Cap nhat trang thai ve sinh",
            "3. Xem danh sach phong can ve sinh",
            "4. Xem lich su ve sinh",
            "5. Tao yeu cau bao tri",
            "6. Cap nhat tien do bao tri",
            "7. Xem chi tiet yeu cau bao tri",
            "8. Xem danh sach phong dang bao tri",
            "9. Xem lich su bao tri",
            "10. Huy yeu cau bao tri",
            "0. Quay lai"};
        DisplayMenu("VE SINH VA BAO TRI", options, sizeof(options) / sizeof(options[0]));

        choice = ReadMenuChoice();

        switch (choice)
        {
        case 1:
            CreateCleaningRequest();
            break;

        case 2:
            UpdateCleaningStatus();
            break;

        case 3:
            DisplayRoomsRequiringCleaning();
            break;

        case 4:
            ViewCleaningHistory();
            break;

        case 5:
            CreateMaintenanceRequest();
            break;

        case 6:
            UpdateMaintenanceProgress();
            break;

        case 7:
            ViewMaintenanceRequestDetails();
            break;

        case 8:
            DisplayRoomsUnderMaintenance();
            break;

        case 9:
            ViewMaintenanceHistory();
            break;

        case 10:
            CancelMaintenanceRequest();
            break;

        case 0:
            return;

        default:
            cout << "\n  Lua chon khong ton tai!";
        }
        if (choice != 0)
            FinishMenuAction(false);

    } while (true);
}

// ============================================================
//                  8. THONG KE VA BAO CAO
// ============================================================

void StatisticsAndReportsMenu()
{
    int choice;

    do
    {
        const char *options[] = {
            "1. Thong ke doanh thu",
            "2. Thong ke cong suat phong",
            "3. Thong ke luot dat phong",
            "4. Thong ke luot luu tru",
            "5. Thong ke dich vu",
            "6. Thong ke tinh hinh huy dat phong",
            "7. Thong ke tinh hinh su dung phong",
            "8. Bao cao tong hop hoat dong khach san",
            "0. Quay lai"};
        DisplayMenu("THONG KE VA BAO CAO", options, sizeof(options) / sizeof(options[0]));

        choice = ReadMenuChoice();

        switch (choice)
        {
        case 1:
            GenerateRevenueStatistics();
            break;

        case 2:
            GenerateRoomOccupancyStatistics();
            break;

        case 3:
            GenerateBookingStatistics();
            break;

        case 4:
            GenerateStayStatistics();
            break;

        case 5:
            GenerateServiceStatistics();
            break;

        case 6:
            GenerateBookingCancellationStatistics();
            break;

        case 7:
            GenerateRoomUsageStatistics();
            break;

        case 8:
            GenerateHotelOperationReport();
            break;

        case 0:
            return;

        default:
            cout << "\n  Lua chon khong ton tai!";
        }
        if (choice != 0)
            FinishMenuAction(false);

    } while (true);
}

// ============================================================
//                  9. QUAN LY LOAI PHONG
// ============================================================

void RoomTypeManagementMenu()
{
    int choice;

    do
    {
        const char *options[] = {
            "1. Them loai phong",
            "2. Cap nhat thong tin loai phong",
            "3. Xoa / Ngung kinh doanh loai phong",
            "4. Tim kiem loai phong",
            "5. Hien thi danh sach loai phong",
            "6. Xem chi tiet loai phong",
            "7. Xem cac phong thuoc loai phong",
            "8. Xem bang gia loai phong",
            "0. Quay lai"};
        DisplayMenu("QUAN LY LOAI PHONG", options, sizeof(options) / sizeof(options[0]));

        choice = ReadMenuChoice();

        switch (choice)
        {
        case 1:
            AddRoomType();
            break;

        case 2:
            UpdateRoomType();
            break;

        case 3:
            DeactivateRoomType();
            break;

        case 4:
            SearchRoomType();
            break;

        case 5:
            DisplayRoomTypeList();
            break;

        case 6:
            ViewRoomTypeDetails();
            break;

        case 7:
            DisplayRoomsByRoomType();
            break;

        case 8:
            ViewRoomTypePriceList();
            break;

        case 0:
            return;

        default:
            cout << "\n  Lua chon khong ton tai!";
        }
        if (choice != 0)
            FinishMenuAction(choice != -1 && choice >= 1 && choice <= 3);

    } while (true);
}

// ============================================================
//          HANG DOI VIP (MENU CON CUA DAT PHONG)
// ============================================================

void VIPBookingQueueMenu()
{
    int choice;

    do
    {
        const char *options[] = {
            "1. Them yeu cau vao hang doi",
            "2. Hien thi danh sach hang doi",
            "3. Xu ly yeu cau uu tien cao nhat",
            "4. Huy yeu cau trong hang doi",
            "5. Xem thong tin yeu cau tiep theo",
            "0. Quay lai"};
        DisplayMenu("HANG DOI DAT PHONG VIP", options, sizeof(options) / sizeof(options[0]));

        choice = ReadMenuChoice();

        switch (choice)
        {
        case 1:
            EnqueueVIPBookingRequest();
            break;

        case 2:
            DisplayVIPBookingQueue();
            break;

        case 3:
            ProcessHighestPriorityRequest();
            break;

        case 4:
            CancelVIPBookingRequest();
            break;

        case 5:
            ViewNextVIPBookingRequest();
            break;

        case 0:
            return;

        default:
            cout << "\n  Lua chon khong ton tai!";
        }
        if (choice != 0)
            FinishMenuAction(choice != -1 &&
                             (choice == 1 || choice == 3 || choice == 4));

    } while (true);
}