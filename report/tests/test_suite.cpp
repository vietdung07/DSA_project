#include <algorithm>
#include <cassert>
#include <cmath>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <random>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "DSA/Structure/AvlTree.hpp"
#include "DSA/Structure/PriorityQueue.hpp"
#include "DSA/Structure/SingleLinkedList.hpp"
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
using namespace structure;
using namespace hotel;
using namespace hotel::data;

namespace
{
    struct TestRecord
    {
        std::string id;
        std::string group;
        std::string name;
        bool passed;
        std::string detail;
    };

    std::vector<TestRecord> g_records;

    void LogResult(const std::string &id, const std::string &group,
                   const std::string &name, bool ok, const std::string &detail)
    {
        g_records.push_back({id, group, name, ok, detail});
        std::cout << (ok ? "[PASS] " : "[FAIL] ") << id << " (" << group << ") - "
                  << name << ": " << detail << '\n';
    }

    template <typename Fn>
    std::string CaptureStderr(Fn fn)
    {
        std::ostringstream oss;
        auto *old = std::cerr.rdbuf(oss.rdbuf());
        fn();
        std::cerr.rdbuf(old);
        return oss.str();
    }

    template <typename Fn>
    std::string CaptureStdout(Fn fn)
    {
        std::ostringstream oss;
        auto *old = std::cout.rdbuf(oss.rdbuf());
        fn();
        std::cout.rdbuf(old);
        return oss.str();
    }

    template <typename Fn>
    std::string RunWithInput(const std::string &input, Fn fn)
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

    std::string AddDays(const std::string &date, int days)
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

    struct CountedKey
    {
        int value = 0;
        static inline std::size_t comparisons = 0;
        CountedKey() = default;
        explicit CountedKey(int v) : value(v) {}
        bool operator<(const CountedKey &o) const { ++comparisons; return value < o.value; }
        bool operator==(const CountedKey &o) const { return value == o.value; }
    };

    struct VIPItem
    {
        int priority = 3;
        std::string date;
        std::string id;
        bool operator<(const VIPItem &o) const
        {
            if (priority != o.priority) return priority > o.priority;
            if (date != o.date) return date > o.date;
            return id > o.id;
        }
    };

    void ResetSharedData(SharedData &d)
    {
        d.customers.clear();
        d.rooms.clear();
        d.roomTypes.clear();
        d.bookings.clear();
        d.stays.clear();
        d.invoices.clear();
        d.payments.clear();
        d.vipBookingRequests.clear();
    }

    void ClearDataDir(const fs::path &dir)
    {
        const char *files[] = {
            "customers.txt", "rooms.txt", "room_types.txt", "bookings.txt",
            "stays.txt", "invoices.txt", "payments.txt", "vip_booking_requests.txt"
        };
        for (const char *f : files)
            std::ofstream out(dir / f, std::ios::trunc);
    }

    void RunDsaTests()
    {
        // TC-DSA-01: SingleLinkedList
        {
            SingleLinkedList<int> sll;
            bool ok = sll.empty() && sll.size() == 0;
            bool threw = false;
            try { (void)sll.front(); } catch (const std::out_of_range &) { threw = true; }
            ok = ok && threw;
            sll.pushBack(10);
            ok = ok && sll.size() == 1 && sll.front() == 10 && sll.back() == 10;
            sll.pushFront(5);
            sll.insert(1, 7);
            ok = ok && sll.at(0) == 5 && sll.at(1) == 7 && sll.at(2) == 10 && sll.search(7) == 1;
            sll.remove(1);
            SingleLinkedList<int> copy(sll);
            copy.popFront();
            ok = ok && sll.size() == 2 && copy.size() == 1 && copy.front() == 10;
            LogResult("TC-DSA-01", "DSA", "SingleLinkedList (boundary/CRUD/copy)", ok, "size/order/copy OK");
        }

        // TC-DSA-02: AvlTree (rotations LL/RR/LR/RL + 5000 random ops vs std::set + height bound)
        {
            auto checkRot = [](const std::vector<int> &seq)
            {
                AvlTree<CountedKey> t;
                for (int k : seq) t.insert(CountedKey(k));
                std::size_t maxComp = 0;
                for (int k : seq)
                {
                    CountedKey::comparisons = 0;
                    if (!t.find(CountedKey(k))) return false;
                    maxComp = std::max(maxComp, CountedKey::comparisons);
                }
                return t.size() == 3 && maxComp <= 4;
            };
            bool rotOk = checkRot({30, 20, 10}) && checkRot({10, 20, 30}) &&
                         checkRot({30, 10, 20}) && checkRot({10, 30, 20});

            AvlTree<CountedKey> avl;
            std::set<int> ref;
            std::mt19937 rng(20261213);
            for (int i = 0; i < 5000; ++i)
            {
                int k = static_cast<int>(rng() % 1000);
                if (i % 3 != 0) { avl.insert(CountedKey(k)); ref.insert(k); }
                else { avl.remove(CountedKey(k)); ref.erase(k); }
            }
            std::vector<int> got, exp(ref.begin(), ref.end());
            avl.inorder([&](const CountedKey &c) { got.push_back(c.value); });
            std::size_t maxComps = 0;
            for (int k : exp)
            {
                CountedKey::comparisons = 0;
                assert(avl.find(CountedKey(k)) != nullptr);
                maxComps = std::max(maxComps, CountedKey::comparisons);
            }
            std::size_t estDepth = (maxComps + 1) / 2;
            std::size_t theoryH = static_cast<std::size_t>(std::floor(1.4404 * std::log2(avl.size() + 2.0)));
            bool ok = rotOk && (got == exp) && (avl.size() == ref.size()) && (estDepth <= theoryH);
            LogResult("TC-DSA-02", "DSA", "AvlTree (LL/RR/LR/RL + 5000 random ops)", ok,
                      "n=" + std::to_string(avl.size()) + ", estDepth=" + std::to_string(estDepth) +
                      "<=" + std::to_string(theoryH));
        }

        // TC-DSA-03: PriorityQueue (direct AVL: empty, VIP ordering, std::greater, ascending/descending 5000)
        {
            PriorityQueue<int> emptyPq;
            std::string err = CaptureStderr([&]() { emptyPq.pop(); (void)emptyPq.top(); });
            bool ok = emptyPq.empty() && !err.empty();

            PriorityQueue<VIPItem> vipPq;
            vipPq.push({3, "2026-12-10", "VIP-003"});
            vipPq.push({1, "2026-12-11", "VIP-004"});
            vipPq.push({1, "2026-12-10", "VIP-002"});
            vipPq.push({1, "2026-12-10", "VIP-001"});
            vipPq.push({2, "2026-12-09", "VIP-005"});
            std::vector<std::string> gotVip;
            while (!vipPq.empty()) { gotVip.push_back(vipPq.top().id); vipPq.pop(); }
            ok = ok && (gotVip == std::vector<std::string>{"VIP-001", "VIP-002", "VIP-004", "VIP-005", "VIP-003"});

            PriorityQueue<int, std::greater<int>> minPq;
            for (int i = 5000; i >= 1; --i) minPq.push(i);
            for (int i = 1; i <= 5000; ++i)
            {
                if (minPq.top() != i) { ok = false; break; }
                minPq.pop();
            }
            ok = ok && minPq.empty();
            LogResult("TC-DSA-03", "DSA", "PriorityQueue (direct AVL, VIP tie-break, 5000 items)", ok,
                      "exact ordering & empty guard OK");
        }
    }

    void RunBusinessAndIntegrityTests(const fs::path &repoData)
    {
        const fs::path origCwd = fs::current_path();
        const fs::path workDir = fs::temp_directory_path() / "dsa_hotel_report_suite";
        const fs::path dataDir = workDir / "data";
        fs::remove_all(workDir);
        fs::create_directories(dataDir);
        for (const auto &e : fs::directory_iterator(repoData))
            if (e.is_regular_file())
                fs::copy_file(e.path(), dataDir / e.path().filename(), fs::copy_options::overwrite_existing);

        fs::current_path(workDir);
        SharedData &shared = GetSharedData();
        storage::Storage store;
        std::string err;

        // TC-INT-01: Sample Load -> Save -> Reload integrity
        ResetSharedData(shared);
        bool loaded = store.Load(shared, err);
        bool saved = loaded && store.Save(shared, err);
        SharedData reloaded;
        bool reloadedOk = saved && store.Load(reloaded, err) &&
                          reloaded.customers.size() == shared.customers.size() &&
                          reloaded.rooms.size() == shared.rooms.size() &&
                          reloaded.bookings.size() == shared.bookings.size() &&
                          reloaded.vipBookingRequests.size() == shared.vipBookingRequests.size();
        LogResult("TC-INT-01", "Integrity", "Load/Save/Reload sample data/", reloadedOk,
                  "customers=" + std::to_string(shared.customers.size()) +
                  ", rooms=" + std::to_string(shared.rooms.size()) +
                  ", bookings=" + std::to_string(shared.bookings.size()));

        // Clean slate for business rule tests
        ResetSharedData(shared);
        ClearDataDir(dataDir);
        assert(store.Load(shared, err));

        const std::string today = management::Today();
        const std::string yesterday = AddDays(today, -1);
        const std::string twoDaysAgo = AddDays(today, -2);
        const std::string tomorrow = AddDays(today, 1);
        const std::string in3Days = AddDays(today, 3);
        const std::string in5Days = AddDays(today, 5);
        const std::string in7Days = AddDays(today, 7);

        // Setup room types, rooms, customers
        RunWithInput("Standard\n2\n500000\nStandard\ny\n", AddRoomType);
        RunWithInput("Deluxe\n3\n1200000\nDeluxe\ny\n", AddRoomType);
        std::string rtStd = shared.roomTypes.at(0).ID;
        std::string rtDlx = shared.roomTypes.at(1).ID;
        RunWithInput("1\n101\n" + rtStd + "\n2\n0\nP101\ny\n", AddRoom);
        RunWithInput("1\n101\n", AddRoom); // duplicate blocked
        RunWithInput("1\n102\n" + rtDlx + "\n3\n0\nP102\ny\n", AddRoom);
        RunWithInput("001200000001\nNguyen Van An\n0901111111\nan@test.vn\nHa Noi\ny\n", AddCustomer);
        RunWithInput("001200000001\n", AddCustomer); // duplicate CCCD blocked
        RunWithInput("001200000002\nTran Thi Binh\n0902222222\nbinh@test.vn\nDa Nang\ny\n", AddCustomer);
        std::string c1 = shared.customers.at(0).ID;
        std::string c2 = shared.customers.at(1).ID;
        LogResult("TC-BIZ-01", "Business", "Unique Room (AVL) & Customer CCCD",
                  shared.rooms.size() == 2 && shared.customers.size() == 2,
                  "rooms=2, customers=2 (duplicates rejected)");

        // TC-BIZ-02: Booking overlap blocked, back-to-back allowed, capacity enforced
        RunWithInput(c1 + "\n" + today + "\n" + in3Days + "\n2\n1\n101\ny\n", CreateBooking);
        std::string bk1ID;
        shared.bookings.inorder([&](const Booking &b) { bk1ID = b.ID; });
        RunWithInput(c2 + "\n" + tomorrow + "\n" + in5Days + "\n1\n1\n101\n", CreateBooking); // overlap
        bool overlapBlocked = (shared.bookings.size() == 1);
        RunWithInput(c2 + "\n" + in3Days + "\n" + in5Days + "\n1\n1\n101\ny\n", CreateBooking); // back-to-back
        bool b2bAllowed = (shared.bookings.size() == 2);
        LogResult("TC-BIZ-02", "Business", "Booking overlap & back-to-back [checkIn, checkOut)",
                  overlapBlocked && b2bAllowed, "overlapBlocked=1, backToBack=1");

        // TC-BIZ-03: Confirm -> Deposit -> CheckIn -> TransferRoom -> CheckOut -> Invoice -> Payment -> Refund
        RunWithInput(bk1ID + "\ny\n", ConfirmBooking);
        RunWithInput(bk1ID + "\n500000\ny\n", RecordDeposit);
        RunWithInput(bk1ID + "\n2\n" + c2 + "\ny\n", CheckIn);
        std::string stay1ID = shared.stays.at(0).ID;
        Room r101p; r101p.Floor = 1; r101p.RoomNumber = 101;
        Room r102p; r102p.Floor = 1; r102p.RoomNumber = 102;
        bool checkInOk = shared.stays.size() == 1 && shared.rooms.find(r101p)->Status == RoomStatus::Occupied;

        RunWithInput(stay1ID + "\n1\n102\ny\n", TransferRoom);
        bool transferOk = shared.rooms.find(r101p)->Status == RoomStatus::Available &&
                          shared.rooms.find(r102p)->Status == RoomStatus::Occupied;

        RunWithInput(stay1ID + "\ny\n", CheckOut);
        Booking bk1p; bk1p.ID = bk1ID;
        bool checkOutOk = shared.stays.at(0).Status == StayStatus::Completed &&
                          shared.bookings.find(bk1p)->Status == BookingStatus::Completed &&
                          shared.rooms.find(r102p)->Status == RoomStatus::Available &&
                          shared.invoices.size() == 1 &&
                          shared.invoices.at(0).Status == InvoiceStatus::PartiallyPaid;

        std::string invID = shared.invoices.at(0).ID;
        RunWithInput(invID + "\n700000\nChuyen khoan\nREF1\ny\n", RecordPayment);
        bool paidOk = shared.invoices.at(0).Status == InvoiceStatus::Paid;
        std::string pay2ID = shared.payments.at(1).ID;
        RunWithInput(pay2ID + "\n200000\nChuyen khoan\nHoan mot phan\nREF2\ny\n", RefundPayment);
        bool refundOk = shared.invoices.at(0).Status == InvoiceStatus::PartiallyPaid && shared.payments.size() == 3;
        LogResult("TC-BIZ-03", "Business", "Lifecycle CheckIn->Transfer->CheckOut->Pay->Refund",
                  checkInOk && transferOk && checkOutOk && paidOk && refundOk,
                  "Room/Booking/Stay/Invoice/Payment consistent");

        // TC-BIZ-04: VIP Priority Queue processing
        RunWithInput(c1 + "\n" + in5Days + "\n" + in7Days + "\n1\n3\n0\n0\nLow priority\ny\n", EnqueueVIPBookingRequest);
        RunWithInput(c2 + "\n" + in5Days + "\n" + in7Days + "\n2\n1\n0\n0\nHigh priority\ny\n", EnqueueVIPBookingRequest);
        VIPBookingRequest expired{};
        expired.ID = "VIP-EXP-01";
        expired.CustomerID = c1;
        expired.Room = {0, 0};
        expired.RequestDate = twoDaysAgo;
        expired.CheckInDate = twoDaysAgo;
        expired.CheckOutDate = yesterday;
        expired.NumberOfGuests = 1;
        expired.Priority = 1;
        expired.Status = VIPRequestStatus::Pending;
        shared.vipBookingRequests.pushBack(expired);

        std::size_t bkBefore = shared.bookings.size();
        RunWithInput("y\n", ProcessHighestPriorityRequest);
        bool vipOk = shared.bookings.size() == bkBefore + 1 &&
                     shared.vipBookingRequests.at(2).Status == VIPRequestStatus::Rejected &&
                     shared.vipBookingRequests.at(1).Status == VIPRequestStatus::Approved &&
                     shared.vipBookingRequests.at(0).Status == VIPRequestStatus::Pending;
        LogResult("TC-BIZ-04", "Business", "VIP Queue priority ordering & expired rejection", vipOk,
                  "expired rejected, priority 1 approved before priority 3");

        // TC-INT-02: Save/Reload after full mutations + broken FK rejection
        bool mutSave = store.Save(shared, err);
        SharedData afterMut;
        bool mutLoad = mutSave && store.Load(afterMut, err) &&
                       afterMut.bookings.size() == shared.bookings.size() &&
                       afterMut.stays.size() == shared.stays.size() &&
                       afterMut.invoices.size() == shared.invoices.size() &&
                       afterMut.payments.size() == shared.payments.size() &&
                       afterMut.vipBookingRequests.size() == shared.vipBookingRequests.size();
        {
            std::ofstream bad(dataDir / "invoices.txt", std::ios::app);
            bad << "\"INV-BAD\" \"ST-NOEXIST\" \"" << c1 << "\" \"" << today << "\" \"" << today
                << "\" 100000 0 0 0 100000 Unpaid\n";
        }
        SharedData badLoad;
        bool fkRejected = !store.Load(badLoad, err);
        LogResult("TC-INT-02", "Integrity", "Post-mutation round-trip & broken FK rejection",
                  mutLoad && fkRejected, "roundTrip=1, brokenFKRejected=1");

        fs::current_path(origCwd);
        fs::remove_all(workDir);
    }
}

int main()
{
    fs::path repoData = fs::is_directory("data") ? fs::absolute("data") : fs::absolute("../data");
    RunDsaTests();
    RunBusinessAndIntegrityTests(repoData);

    int passed = 0;
    for (const auto &r : g_records)
        if (r.passed) ++passed;
    std::cout << "\nSUMMARY: " << passed << "/" << g_records.size() << " PASSED.\n";
    return passed == static_cast<int>(g_records.size()) ? 0 : 1;
}
