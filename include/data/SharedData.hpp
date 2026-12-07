
#pragma once

#include <vector>
#include <string>
namespace hotel
{
    enum class RoomStatus
    {
        Available,
        Occupied,
        Reserved,
        Cleaning,
        Maintenance
    };
    namespace data
    {

        // ============================================================
        //                  DOMAIN DATA TYPES
        // ============================================================

        struct Customer
        {
            std::string ID;
            std::string FullName;
            std::string PhoneNumber;
            std::string Email;
            std::string Address;
            std::string IdentityNumber;
        };

        struct Room
        {
            std::string RoomTypeID;
            int Capacity;
            double PricePerNight;
            RoomStatus Status;
            std::string Description;
        };

        struct RoomType
        {
            std::string ID;
            std::string Name;

            int Capacity;
            double BasePrice;

            std::string Description;
        };

        struct Booking
        {
            std::string ID;

            std::string CustomerID;
            std::string RoomID;

            std::string BookingDate;
            std::string CheckInDate;
            std::string CheckOutDate;

            int NumberOfGuests;

            double TotalPrice;

            std::string Status;
        };

        struct Stay
        {
            std::string ID;

            std::string BookingID;
            std::string CustomerID;
            std::string RoomID;

            std::string ActualCheckIn;
            std::string ActualCheckOut;

            std::string Status;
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
            std::string ID;

            std::string StayID;
            std::string CustomerID;

            std::string IssueDate;
            std::string DueDate;

            double RoomCharge;
            double ServiceCharge;
            double Discount;
            double Tax;
            double TotalAmount;

            std::string Status;
        };

        struct Payment
        {
            std::string ID;

            std::string InvoiceID;

            double Amount;

            std::string PaymentDate;
            std::string PaymentMethod;
            std::string TransactionReference;

            std::string Status;
        };

        struct CleaningRequest
        {
            std::string ID;

            std::string RoomID;

            std::string RequestDate;
            std::string CompletionDate;

            std::string Priority;
            std::string Status;

            std::string Description;
            std::string AssignedEmployeeID;
        };

        struct MaintenanceRequest
        {
            std::string ID;

            std::string RoomID;

            std::string RequestDate;
            std::string CompletionDate;

            std::string Priority;
            std::string Status;

            std::string Description;
            std::string AssignedEmployeeID;

            double RepairCost;
        };

        struct VIPBookingRequest
        {
            std::string ID;

            std::string CustomerID;
            std::string RoomID;

            std::string RequestDate;
            std::string CheckInDate;
            std::string CheckOutDate;

            std::string SpecialRequirements;
            std::string ApprovalStatus;

            std::string ApprovedBy;
        };

        // struct OperationRecord
        // {
        //     // TODO: Thong tin thao tac de hoan tac
        // };

        // ============================================================
        //                  SHARED APPLICATION DATA
        // ============================================================

        using CustomerList = std::vector<Customer>; // tam thoi
        using RoomList = std::vector<Room>;         // tam thoi array 2 dimension
        using RoomTypeList = std::vector<RoomType>; // tam thoi 
        using BookingList = std::vector<Booking>;   // tam thoi
        using StayList = std::vector<Stay>;         // tam thoi
        // using ServiceList =  std::vector<Service>;
        // using ServiceUsageList =  std::vector<ServiceUsage>;
        using InvoiceList = std::vector<Invoice>;                       // tam thoi
        using PaymentList = std::vector<Payment>;                       // tam thoi
        using CleaningRequestList = std::vector<CleaningRequest>;       // tam thoi
        using MaintenanceRequestList = std::vector<MaintenanceRequest>; // tam thoi
        using VIPBookingRequestList = std::vector<VIPBookingRequest>;   // priority queue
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

        inline SharedData &GetSharedData()
        {
            static SharedData instance;
            return instance;
        }

    } // namespace data
} // namespace hotel
