#include <cassert>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "data/ManagementHelpers.hpp"
#include "data/SharedData.hpp"
#include "data/Storage.hpp"
#include "function/BookingManagement.hpp"
#include "function/CustomerManagement.hpp"
#include "function/InvoiceAndPayment.hpp"
#include "function/RoomManagement.hpp"
#include "function/RoomTypeManagement.hpp"
#include "function/StayManagement.hpp"
#include "function/VIPBookingQueue.hpp"

namespace fs = std::filesystem;
using namespace hotel;
using namespace hotel::data;

static std::string AddDays(const std::string &date, int days)
{
    std::tm tm{};
    tm.tm_year = std::stoi(date.substr(0, 4)) - 1900;
    tm.tm_mon = std::stoi(date.substr(5, 2)) - 1;
    tm.tm_mday = std::stoi(date.substr(8, 2)) + days;
    tm.tm_hour = 12;
    std::mktime(&tm);
    std::ostringstream oss;
    oss << std::setfill('0') << std::setw(4) << (tm.tm_year + 1900) << '-'
        << std::setw(2) << (tm.tm_mon + 1) << '-'
        << std::setw(2) << tm.tm_mday;
    return oss.str();
}

static void ResetSharedData(SharedData &data)
{
    data.customers.clear();
    data.rooms.clear();
    data.roomTypes.clear();
    data.bookings.clear();
    data.stays.clear();
    data.invoices.clear();
    data.payments.clear();
    data.vipBookingRequests.clear();
}

static void ClearDataDir(const fs::path &dir)
{
    const char *files[] = {
        "customers.txt", "rooms.txt", "room_types.txt", "bookings.txt",
        "stays.txt", "invoices.txt", "payments.txt", "vip_booking_requests.txt"
    };
    for (const char *f : files)
    {
        std::ofstream out(dir / f, std::ios::trunc);
    }
}

static fs::path FindRepoDataDir()
{
    if (fs::is_directory("data"))
        return fs::absolute("data");
    if (fs::is_directory("../data"))
        return fs::absolute("../data");
    return {};
}

template <typename Fn>
static std::string RunWithInput(const std::string &input, Fn fn)
{
    std::istringstream iss(input);
    std::ostringstream oss;
    auto *oldCin = std::cin.rdbuf(iss.rdbuf());
    auto *oldCout = std::cout.rdbuf(oss.rdbuf());
    fn();
    std::cin.rdbuf(oldCin);
    std::cout.rdbuf(oldCout);
    return oss.str();
}

int main()
{
    const fs::path origCwd = fs::current_path();
    const fs::path repoData = FindRepoDataDir();
    if (repoData.empty())
    {
        std::cerr << "Khong tim thay thu muc data/.\n";
        return 1;
    }

    const fs::path workDir = fs::temp_directory_path() / "dsa_hotel_test_run";
    const fs::path dataDir = workDir / "data";
    fs::remove_all(workDir);
    fs::create_directories(dataDir);

    // ---------------------------------------------------------
    // TEST 0: Load existing sample data from repo data/
    // ---------------------------------------------------------
    for (const auto &entry : fs::directory_iterator(repoData))
    {
        if (entry.is_regular_file())
            fs::copy_file(entry.path(), dataDir / entry.path().filename(), fs::copy_options::overwrite_existing);
    }
    fs::current_path(workDir);

    SharedData &shared = GetSharedData();
    storage::Storage store;
    std::string err;
    bool loadedSample = store.Load(shared, err);
    std::cout << "[TEST 0] Load repo sample data/: " << (loadedSample ? "PASS" : "FAIL: " + err)
              << " (customers=" << shared.customers.size()
              << ", roomTypes=" << shared.roomTypes.size()
              << ", rooms=" << shared.rooms.size()
              << ", bookings=" << shared.bookings.size()
              << ", vip=" << shared.vipBookingRequests.size() << ")\n";

    // Start clean for automated scenario tests
    ResetSharedData(shared);
    ClearDataDir(dataDir);
    assert(store.Load(shared, err));

    const std::string today = management::Today();
    const std::string yesterday = AddDays(today, -1);
    const std::string twoDaysAgo = AddDays(today, -2);
    const std::string tomorrow = AddDays(today, 1);
    const std::string in3Days = AddDays(today, 3);
    const std::string in10Days = AddDays(today, 10);
    const std::string in12Days = AddDays(today, 12);

    // ---------------------------------------------------------
    // TEST 1: End-to-End Business Flow
    // ---------------------------------------------------------
    std::cout << "\n=== TEST 1: LUONG NGHIEP VU CHINH ===\n";
    RunWithInput("Deluxe\n2\n1000000\nPhong Deluxe\ny\n", AddRoomType);
    assert(shared.roomTypes.size() == 1);
    std::string rtID = shared.roomTypes.at(0).ID;

    RunWithInput("1\n101\n" + rtID + "\n2\n0\nPhong 101\ny\n", AddRoom);
    RunWithInput("1\n102\n" + rtID + "\n2\n1500000\nPhong 102\ny\n", AddRoom);
    assert(shared.rooms.size() == 2);

    RunWithInput("001200000001\nNguyen Van A\n0901234567\na@test.com\nHanoi\ny\n", AddCustomer);
    RunWithInput("001200000002\nTran Thi B\n0907654321\nb@test.com\nHanoi\ny\n", AddCustomer);
    RunWithInput("001200000003\nLe Van C\n0909999999\nc@test.com\nHanoi\ny\n", AddCustomer);
    assert(shared.customers.size() == 3);
    std::string custA = shared.customers.at(0).ID;
    std::string custB = shared.customers.at(1).ID;
    std::string custC = shared.customers.at(2).ID;

    // Create Booking for custA on 1-101 from today to in3Days (3 nights @ 1,000,000 = 3,000,000)
    RunWithInput(custA + "\n" + today + "\n" + in3Days + "\n1\n1\n101\ny\n", CreateBooking);
    assert(shared.bookings.size() == 1);
    std::string bk1ID;
    shared.bookings.inorder([&](const Booking &b) { bk1ID = b.ID; });
    Booking bk1Probe;
    bk1Probe.ID = bk1ID;
    Booking *bk1 = shared.bookings.find(bk1Probe);
    assert(bk1 && bk1->TotalPrice == 3000000.0 && bk1->Status == BookingStatus::Pending);

    RunWithInput(bk1ID + "\ny\n", ConfirmBooking);
    assert(bk1->Status == BookingStatus::Confirmed);

    RunWithInput(bk1ID + "\n1000000\ny\n", RecordDeposit);
    assert(bk1->DepositPaid == 1000000.0);

    RunWithInput(bk1ID + "\n1\ny\n", CheckIn);
    assert(shared.stays.size() == 1);
    Room r101Probe;
    r101Probe.Floor = 1;
    r101Probe.RoomNumber = 101;
    Room *r101 = shared.rooms.find(r101Probe);
    assert(r101 && r101->Status == RoomStatus::Occupied);
    std::string st1ID = shared.stays.at(0).ID;

    // 1A: Try Check-out on the SAME day (today)
    std::string outSameDayCO = RunWithInput(st1ID + "\ny\n", CheckOut);
    assert(shared.stays.at(0).Status == StayStatus::Completed);
    assert(shared.invoices.size() == 1 && shared.invoices.at(0).RoomCharge == 1000000.0);
    assert(shared.payments.size() == 1 && shared.payments.at(0).Amount == 1000000.0);
    std::cout << "[TEST 1A] Same-day CheckOut after CheckIn today: "
              << (shared.stays.at(0).Status == StayStatus::Active ? "BLOCKED [BUG!]" : "ALLOWED (PASS)") << "\n";

    // 1B: Check out a separate stay after two nights and apply its deposit.
    Booking bkNight;
    bkNight.ID = "BK-MULTINIGHT-0001";
    bkNight.CustomerID = custA;
    bkNight.Room = {1, 101};
    bkNight.BookingDate = twoDaysAgo;
    bkNight.CheckInDate = twoDaysAgo;
    bkNight.CheckOutDate = tomorrow;
    bkNight.NumberOfGuests = 1;
    bkNight.PricePerNight = 1000000.0;
    bkNight.TotalPrice = 3000000.0;
    bkNight.DepositPaid = 1000000.0;
    bkNight.Status = BookingStatus::Confirmed;
    shared.bookings.insert(bkNight);
    Stay stayNight;
    stayNight.ID = "ST-MULTINIGHT-0001";
    stayNight.BookingID = bkNight.ID;
    stayNight.CustomerID = custA;
    stayNight.Room = {1, 101};
    stayNight.GuestIDs.pushBack(custA);
    stayNight.ActualCheckIn = twoDaysAgo;
    stayNight.Status = StayStatus::Active;
    shared.stays.pushBack(stayNight);
    r101->Status = RoomStatus::Occupied;
    RunWithInput(stayNight.ID + "\ny\n", CheckOut);
    assert(shared.stays.back().Status == StayStatus::Completed);
    Booking bkNightProbe;
    bkNightProbe.ID = bkNight.ID;
    assert(shared.bookings.find(bkNightProbe)->Status == BookingStatus::Completed);
    assert(r101->Status == RoomStatus::Available);
    assert(shared.invoices.size() == 2 && shared.payments.size() == 2);
    const Invoice &inv1 = shared.invoices.at(1);
    assert(inv1.RoomCharge == 2000000.0 && inv1.Status == InvoiceStatus::PartiallyPaid);
    assert(shared.payments.at(1).Amount == 1000000.0);
    std::cout << "[TEST 1B] CheckOut after 2 nights (DepositPaid=1,000,000):\n";
    std::cout << "  Invoice RoomCharge=" << inv1.RoomCharge
              << ", TotalAmount=" << inv1.TotalAmount
              << ", PaymentsCount=" << shared.payments.size()
              << ", Status=" << static_cast<int>(inv1.Status)
              << " (0=Unpaid, 1=PartiallyPaid, 2=Paid)\n";

    // 1C: Pay the invoice once, then try paying again
    RunWithInput(inv1.ID + "\n1000000\nTien mat\nREF1\ny\n", RecordPayment);
    assert(inv1.Status == InvoiceStatus::Paid);
    const std::size_t paymentCountAfterSettlement = shared.payments.size();
    RunWithInput(inv1.ID + "\n1000\nTien mat\nREF2\ny\n", RecordPayment);
    assert(shared.payments.size() == paymentCountAfterSettlement);
    std::cout << "[TEST 1C] Duplicate payment on Paid invoice blocked: "
              << (shared.payments.size() == paymentCountAfterSettlement ? "PASS" : "FAIL") << "\n";

    Booking bkOverdeposit;
    bkOverdeposit.ID = "BK-OVERDEPOSIT-0001";
    bkOverdeposit.CustomerID = custA;
    bkOverdeposit.Room = {1, 101};
    bkOverdeposit.BookingDate = today;
    bkOverdeposit.CheckInDate = today;
    bkOverdeposit.CheckOutDate = in3Days;
    bkOverdeposit.NumberOfGuests = 1;
    bkOverdeposit.PricePerNight = 1000000.0;
    bkOverdeposit.TotalPrice = 3000000.0;
    bkOverdeposit.DepositPaid = 3000000.0;
    bkOverdeposit.Status = BookingStatus::Confirmed;
    shared.bookings.insert(bkOverdeposit);
    Stay stayOverdeposit;
    stayOverdeposit.ID = "ST-OVERDEPOSIT-0001";
    stayOverdeposit.BookingID = bkOverdeposit.ID;
    stayOverdeposit.CustomerID = custA;
    stayOverdeposit.Room = {1, 101};
    stayOverdeposit.GuestIDs.pushBack(custA);
    stayOverdeposit.ActualCheckIn = today;
    stayOverdeposit.Status = StayStatus::Active;
    shared.stays.pushBack(stayOverdeposit);
    r101->Status = RoomStatus::Occupied;
    const std::size_t paymentsBeforeOverdeposit = shared.payments.size();
    RunWithInput(stayOverdeposit.ID + "\ny\ny\n", CheckOut);
    assert(shared.invoices.size() == 3 && shared.payments.size() == paymentsBeforeOverdeposit + 2);
    const Invoice &overdepositInvoice = shared.invoices.back();
    const Payment &depositCharge = shared.payments.at(paymentsBeforeOverdeposit);
    const Payment &depositRefund = shared.payments.at(paymentsBeforeOverdeposit + 1);
    assert(overdepositInvoice.TotalAmount == 1000000.0 && overdepositInvoice.Status == InvoiceStatus::Paid);
    assert(depositCharge.Type == PaymentType::Charge && depositCharge.Amount == 3000000.0);
    assert(depositRefund.Type == PaymentType::Refund && depositRefund.Amount == 2000000.0);
    assert(depositRefund.RelatedPaymentID == depositCharge.ID);
    std::cout << "[TEST 1D] Excess booking deposit is recorded and the surplus refunded: PASS\n";

    // ---------------------------------------------------------
    // TEST 2: Save & Reload Persistence + Capacity Corruption
    // ---------------------------------------------------------
    std::cout << "\n=== TEST 2: LUU VA DOC DU LIEU (DATA/) ===\n";
    assert(store.Save(shared, err));
    SharedData reloaded;
    bool reloadOk = store.Load(reloaded, err);
    std::cout << "[TEST 2A] Save & Reload round-trip: " << (reloadOk ? "PASS" : "FAIL: " + err) << "\n";
    assert(reloadOk);
    assert(reloaded.customers.size() == shared.customers.size());
    assert(reloaded.rooms.size() == shared.rooms.size());
    assert(reloaded.bookings.size() == shared.bookings.size());
    assert(reloaded.stays.size() == shared.stays.size());
    assert(reloaded.invoices.size() == shared.invoices.size());
    assert(reloaded.payments.size() == shared.payments.size());

    Booking histBk;
    histBk.ID = "BK-HIST-0001";
    histBk.CustomerID = custA;
    histBk.Room = {1, 102};
    histBk.BookingDate = twoDaysAgo;
    histBk.CheckInDate = twoDaysAgo;
    histBk.CheckOutDate = yesterday;
    histBk.NumberOfGuests = 2;
    histBk.PricePerNight = 1500000.0;
    histBk.TotalPrice = 1500000.0;
    histBk.Status = BookingStatus::Completed;
    shared.bookings.insert(histBk);

    RunWithInput("1\n102\n2\n1\ny\n", UpdateRoom);
    Room r102Probe;
    r102Probe.Floor = 1;
    r102Probe.RoomNumber = 102;
    Room *r102 = shared.rooms.find(r102Probe);
    std::cout << "[TEST 2B] UpdateRoom reduced capacity of 1-102 to " << r102->Capacity
              << " despite historical booking with 2 guests.\n";
    assert(store.Save(shared, err));
    SharedData reloadAfterCap;
    bool reloadCapOk = store.Load(reloadAfterCap, err);
    std::cout << "[TEST 2C] Reload after UpdateRoom capacity reduction: "
              << (reloadCapOk ? "PASS" : "FAIL [BUG!]: " + err) << "\n";
    r102->Capacity = 2;
    shared.bookings.remove(histBk);
    assert(store.Save(shared, err));

    // ---------------------------------------------------------
    // TEST 3: Major Logic Conflicts
    // ---------------------------------------------------------
    std::cout << "\n=== TEST 3: XUNG DOT LOGIC LON ===\n";

    // 3A. Double booking same dates on Room 1-101
    RunWithInput(custA + "\n" + tomorrow + "\n" + in3Days + "\n1\n1\n101\ny\n", CreateBooking);
    std::size_t bkCountBeforeDup = shared.bookings.size();
    RunWithInput(custB + "\n" + tomorrow + "\n" + in3Days + "\n1\n1\n101\n", CreateBooking);
    std::cout << "[TEST 3A] Double booking on overlapping dates blocked: "
              << (shared.bookings.size() == bkCountBeforeDup ? "PASS" : "FAIL") << "\n";

    // 3B & 3C. Back-to-back bookings & Active Stay conflicts on Room 1-102
    Booking bkX;
    bkX.ID = "BK-PREV-0102";
    bkX.CustomerID = custA;
    bkX.Room = {1, 102};
    bkX.BookingDate = twoDaysAgo;
    bkX.CheckInDate = twoDaysAgo;
    bkX.CheckOutDate = today;
    bkX.NumberOfGuests = 1;
    bkX.PricePerNight = 1500000.0;
    bkX.TotalPrice = 3000000.0;
    bkX.Status = BookingStatus::Confirmed;
    shared.bookings.insert(bkX);

    RunWithInput(custB + "\n" + today + "\n" + tomorrow + "\n1\n1\n102\ny\n", CreateBooking);
    std::string bkYID;
    shared.bookings.inorder([&](const Booking &b) {
        if (b.Room.RoomNumber == 102 && b.CustomerID == custB && b.Status == BookingStatus::Pending) bkYID = b.ID;
    });
    assert(!bkYID.empty());
    RunWithInput(bkYID + "\ny\n", ConfirmBooking);

    Stay stX;
    stX.ID = "ST-PREV-0102";
    stX.BookingID = bkX.ID;
    stX.CustomerID = custA;
    stX.Room = {1, 102};
    stX.GuestIDs.pushBack(custA);
    stX.ActualCheckIn = twoDaysAgo;
    stX.Status = StayStatus::Active;
    shared.stays.pushBack(stX);
    r102->Status = RoomStatus::Occupied;

    std::size_t bkCountBeforeFuture = shared.bookings.size();
    RunWithInput(custB + "\n" + in10Days + "\n" + in12Days + "\n1\n1\n102\ny\n", CreateBooking);
    assert(shared.bookings.size() == bkCountBeforeFuture + 1);
    bool futureBookingCreated = false;
    shared.bookings.inorder([&](const Booking &booking)
    {
        if (booking.CustomerID == custB && booking.Room == RoomKey{1, 102} &&
            booking.CheckInDate == in10Days && booking.CheckOutDate == in12Days)
            futureBookingCreated = true;
    });
    assert(futureBookingCreated);
    std::cout << "[TEST 3B] Booking Room 1-102 for +10..+12 days while active stay is ongoing: "
              << (shared.bookings.size() == bkCountBeforeFuture + 1 ? "ALLOWED (PASS)" : "FALSELY BLOCKED [BUG!]") << "\n";

    std::size_t staysBefore = shared.stays.size();
    RunWithInput(bkYID + "\n1\ny\n", CheckIn);
    assert(shared.stays.size() == staysBefore && r102->Status == RoomStatus::Occupied);
    std::cout << "[TEST 3C] CheckIn into Room 1-102 while ALREADY Occupied by another active stay: "
              << (shared.stays.size() > staysBefore ? "ALLOWED DOUBLE OCCUPANCY [BUG!]" : "BLOCKED (PASS)") << "\n";

    // 3D. UpdateRoomOperationStatus setting an Occupied room (with active stay) to Available
    RunWithInput("1\n102\n1\ny\n", UpdateRoomOperationStatus);
    assert(r102->Status == RoomStatus::Occupied);
    std::cout << "[TEST 3D] UpdateRoomOperationStatus changed Occupied room to Status="
              << static_cast<int>(r102->Status) << " (0=Available) -> "
              << (r102->Status == RoomStatus::Available ? "ALLOWED [BUG!]" : "BLOCKED") << "\n";

    // 3E. Deactivate RoomType / Room / Customer while referenced
    RunWithInput(rtID + "\ny\n", DeactivateRoomType);
    std::cout << "[TEST 3E-1] DeactivateRoomType with active rooms blocked: "
              << (shared.roomTypes.at(0).Active ? "PASS" : "FAIL") << "\n";

    RunWithInput("1\n101\ny\n", DeactivateRoom);
    std::cout << "[TEST 3E-2] DeactivateRoom with future booking blocked: "
              << (r101->Active ? "PASS" : "FAIL") << "\n";

    RunWithInput("1\n103\n" + rtID + "\n2\n0\nPhong 103\ny\n", AddRoom);
    Room r103Probe;
    r103Probe.Floor = 1;
    r103Probe.RoomNumber = 103;
    Room *r103 = shared.rooms.find(r103Probe);
    Booking bkTodayEnd;
    bkTodayEnd.ID = "BK-TODAY-END";
    bkTodayEnd.CustomerID = custC;
    bkTodayEnd.Room = {1, 103};
    bkTodayEnd.BookingDate = yesterday;
    bkTodayEnd.CheckInDate = yesterday;
    bkTodayEnd.CheckOutDate = today;
    bkTodayEnd.NumberOfGuests = 1;
    bkTodayEnd.PricePerNight = 1000000.0;
    bkTodayEnd.TotalPrice = 1000000.0;
    bkTodayEnd.Status = BookingStatus::Confirmed;
    shared.bookings.insert(bkTodayEnd);

    RunWithInput("1\n103\ny\n", DeactivateRoom);
    assert(r103->Active);
    std::cout << "[TEST 3E-3] DeactivateRoom when Confirmed booking has CheckOutDate == Today: "
              << (!r103->Active ? "ALLOWED [BUG!]" : "BLOCKED (PASS)") << "\n";

    RunWithInput(custC + "\ny\n", DeactivateCustomer);
    const Customer *cC = nullptr;
    shared.customers.traverse([&](const Customer &c) { if (c.ID == custC) cC = &c; });
    assert(cC && cC->Active);
    std::cout << "[TEST 3E-4] DeactivateCustomer when Confirmed booking has CheckOutDate == Today: "
              << (cC && !cC->Active ? "ALLOWED [BUG!]" : "BLOCKED (PASS)") << "\n";

    Customer reactivationProbe;
    reactivationProbe.ID = "C-REACTIVATE-0001";
    reactivationProbe.IdentityNumber = "ID-REACTIVATE-0001";
    reactivationProbe.Active = false;
    shared.customers.pushBack(reactivationProbe);
    std::string reactivationOutput = RunWithInput(reactivationProbe.ID + "\ny\n", ReactivateCustomer);
    const Customer *reactivatedCustomer = nullptr;
    shared.customers.traverse([&](const Customer &customer)
    {
        if (customer.ID == reactivationProbe.ID)
            reactivatedCustomer = &customer;
    });
    assert(reactivatedCustomer && reactivatedCustomer->Active);
    assert(reactivationOutput.find("Da kich hoat lai khach hang") != std::string::npos);
    std::cout << "[TEST 3E-5] Reactivate inactive customer: "
              << (reactivatedCustomer && reactivatedCustomer->Active ? "PASS" : "FAIL") << "\n";

    // 3F. Zero-total invoice (Discount == RoomCharge) stuck in Unpaid
    Stay stZero;
    stZero.ID = "ST-ZERO-0001";
    stZero.BookingID = bk1ID;
    stZero.CustomerID = custA;
    stZero.Room = {1, 101};
    stZero.GuestIDs.pushBack(custA);
    stZero.ActualCheckIn = twoDaysAgo;
    stZero.ActualCheckOut = yesterday;
    stZero.Status = StayStatus::Completed;
    shared.stays.pushBack(stZero);
    RunWithInput("ST-ZERO-0001\n1000000\n0\ny\n", CreateInvoice);
    const Invoice &invZero = shared.invoices.back();
    const std::size_t paymentsBeforeZeroInvoice = shared.payments.size();
    std::string outZeroPay = RunWithInput(invZero.ID + "\n", RecordPayment);
    assert(invZero.Status == InvoiceStatus::Paid);
    assert(shared.payments.size() == paymentsBeforeZeroInvoice);
    std::cout << "[TEST 3F] Zero-total invoice (TotalAmount=" << invZero.TotalAmount
              << ") Status=" << static_cast<int>(invZero.Status)
              << " (2=Paid), no payment required: "
              << (outZeroPay.find("da duoc thanh toan") != std::string::npos ? "PASS" : "FAIL") << "\n";

    // 3G. VIP Queue processing an expired VIP request (CheckOutDate in the past!)
    VIPBookingRequest expiredVip;
    expiredVip.ID = "VIP-OLD-1";
    expiredVip.CustomerID = custA;
    expiredVip.Room = {1, 101};
    expiredVip.RequestDate = twoDaysAgo;
    expiredVip.CheckInDate = twoDaysAgo;
    expiredVip.CheckOutDate = yesterday;
    expiredVip.NumberOfGuests = 1;
    expiredVip.Priority = 1;
    expiredVip.SpecialRequirements = "Old";
    expiredVip.Status = VIPRequestStatus::Pending;
    shared.vipBookingRequests.pushBack(expiredVip);
    std::size_t bkBeforeVip = shared.bookings.size();
    RunWithInput("y\n", ProcessHighestPriorityRequest);
    assert(shared.bookings.size() == bkBeforeVip);
    assert(shared.vipBookingRequests.back().Status == VIPRequestStatus::Rejected);
    std::cout << "[TEST 3G] ProcessHighestPriorityRequest on expired VIP request (CheckOutDate < Today): "
              << (shared.bookings.size() > bkBeforeVip ? "CREATED PAST BOOKING [BUG!]" : "REJECTED (PASS)") << "\n";

    // 3H: TransferRoom into an Occupied room when source booking CheckOutDate < Today (overstayed)
    RunWithInput("1\n104\n" + rtID + "\n2\n0\nPhong 104\ny\n", AddRoom);
    Room r104Probe;
    r104Probe.Floor = 1;
    r104Probe.RoomNumber = 104;
    Room *r104 = shared.rooms.find(r104Probe);
    Booking bk104;
    bk104.ID = "BK-104-OCC";
    bk104.CustomerID = custA;
    bk104.Room = {1, 104};
    bk104.BookingDate = today;
    bk104.CheckInDate = today;
    bk104.CheckOutDate = tomorrow;
    bk104.NumberOfGuests = 1;
    bk104.PricePerNight = 1000000.0;
    bk104.TotalPrice = 1000000.0;
    bk104.Status = BookingStatus::Confirmed;
    shared.bookings.insert(bk104);
    Stay st104;
    st104.ID = "ST-104-OCC";
    st104.BookingID = bk104.ID;
    st104.CustomerID = custA;
    st104.Room = {1, 104};
    st104.GuestIDs.pushBack(custA);
    st104.ActualCheckIn = today;
    st104.Status = StayStatus::Active;
    shared.stays.pushBack(st104);
    r104->Status = RoomStatus::Occupied;

    Booking *bkXPtr = shared.bookings.find(bkX);
    bkXPtr->CheckOutDate = yesterday;
    RunWithInput(stX.ID + "\n1\n104\ny\n", TransferRoom);
    Stay *stXPtr = nullptr;
    shared.stays.traverse([&](Stay &s) { if (s.ID == stX.ID) stXPtr = &s; });
    assert(stXPtr && stXPtr->Room.RoomNumber == 102 && bkXPtr->Room.RoomNumber == 102);
    std::cout << "[TEST 3H] TransferRoom of overstayed Stay into Occupied Room 1-104: "
              << (stXPtr && stXPtr->Room.RoomNumber == 104 ? "ALLOWED DOUBLE OCCUPANCY [BUG!]" : "BLOCKED (PASS)") << "\n";

    RunWithInput("1\n105\n" + rtID + "\n2\n0\nPhong 105\ny\n", AddRoom);
    RunWithInput(stX.ID + "\n1\n105\ny\n", TransferRoom);
    bkXPtr = shared.bookings.find(bkX);
    assert(stXPtr && stXPtr->Room.RoomNumber == 105);
    assert(bkXPtr && bkXPtr->CheckOutDate == tomorrow && bkXPtr->TotalPrice == 3000000.0);
    std::cout << "[TEST 3I] Transfer of an overstay to an available room extends checkout and charges through today: PASS\n";

    fs::current_path(origCwd);
    fs::remove_all(workDir);
    std::cout << "\nALL AUTOMATED SCENARIOS COMPLETED.\n";
    return 0;
}
