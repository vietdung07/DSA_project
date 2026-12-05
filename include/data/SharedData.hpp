
#pragma once

#include <vector>
#include <string>
namespace hotel {
namespace data {

// ============================================================
//                  DOMAIN DATA TYPES
// ============================================================

struct Customer
{
    std::string ID;
    std::string FullName;
    std::string PhoneNumber;
    std::string Email;
};

struct Room
{
    // TODO: Thong tin phong
};

struct RoomType
{
    // TODO: Thong tin loai phong
};

struct Booking
{
    // TODO: Thong tin dat phong
};

struct Stay
{
    // TODO: Thong tin luu tru
};

struct Service
{
    // TODO: Thong tin dich vu
};

struct ServiceUsage
{
    // TODO: Thong tin su dung dich vu
};

struct Invoice
{
    // TODO: Thong tin hoa don
};

struct Payment
{
    // TODO: Thong tin thanh toan
};

struct CleaningRequest
{
    // TODO: Yeu cau ve sinh
};

struct MaintenanceRequest
{
    // TODO: Yeu cau bao tri
};

struct VIPBookingRequest
{
    // TODO: Yeu cau dat phong VIP
};

// struct OperationRecord
// {
//     // TODO: Thong tin thao tac de hoan tac
// };


// ============================================================
//                  SHARED APPLICATION DATA
// ============================================================

using CustomerList = std::vector<Customer>; //tam thoi
using RoomList =  std::vector<Room>; //tam thoi
using RoomTypeList =  std::vector<RoomType>; //tam thoi
using BookingList =  std::vector<Booking>; //tam thoi
using StayList =  std::vector<Stay>; //tam thoi
// using ServiceList =  std::vector<Service>;
// using ServiceUsageList =  std::vector<ServiceUsage>;
using InvoiceList =  std::vector<Invoice>; //tam thoi
using PaymentList =  std::vector<Payment>; //tam thoi 
using CleaningRequestList =  std::vector<CleaningRequest>; //tam thoi
using MaintenanceRequestList =  std::vector<MaintenanceRequest>; //tam thoi
using VIPBookingRequestList =  std::vector<VIPBookingRequest>; //tam thoi
struct SharedData
{
    CustomerList customers;
    RoomList rooms;
    RoomTypeList roomTypes;
    BookingList bookings;
    StayList stays;
    // ServiceList services;
    // ServiceUsageList serviceUsages;
    InvoiceList invoices;
    PaymentList payments;
    CleaningRequestList cleaningRequests;
    MaintenanceRequestList maintenanceRequests;
    VIPBookingRequestList vipBookingRequests;
};


// ============================================================
//                  SHARED DATA ACCESS
// ============================================================

inline SharedData& GetSharedData()
{
    static SharedData instance;
    return instance;
}

} // namespace data
} // namespace hotel
