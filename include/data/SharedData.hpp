
#pragma once

#include "DSA/Structure/AvlTree.hpp"
#include "DSA/Structure/SingleLinkedList.hpp"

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

    enum class BookingStatus
    {
        Pending,
        Confirmed,
        Cancelled,
        NoShow,
        Completed
    };

    enum class StayStatus
    {
        Active,
        Completed
    };

    enum class InvoiceStatus
    {
        Unpaid,
        PartiallyPaid,
        Paid,
        Cancelled
    };

    enum class PaymentType
    {
        Charge,
        Refund
    };

    enum class VIPRequestStatus
    {
        Pending,
        Approved,
        Cancelled,
        Rejected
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
            bool Active = true;
        };

        struct Room
        {
            int Floor = 0;
            int RoomNumber = 0;
            std::string RoomTypeID;
            int Capacity = 0;
            double PricePerNight = 0.0;
            RoomStatus Status = RoomStatus::Available;
            std::string Description;
            bool Active = true;

            bool operator<(const Room &other) const
            {
                if (Floor != other.Floor)
                    return Floor < other.Floor;
                return RoomNumber < other.RoomNumber;
            }
        };

        struct RoomKey
        {
            int Floor = 0;
            int RoomNumber = 0;

            bool operator==(const RoomKey &other) const
            {
                return Floor == other.Floor && RoomNumber == other.RoomNumber;
            }
        };

        using IDList = structure::SingleLinkedList<std::string>;

        struct RoomType
        {
            std::string ID;
            std::string Name;

            int Capacity = 0;
            double BasePrice = 0.0;

            std::string Description;
            bool Active = true;
        };

        struct Booking
        {
            std::string ID;

            std::string CustomerID;
            RoomKey Room;

            std::string BookingDate;
            std::string CheckInDate;
            std::string CheckOutDate;

            int NumberOfGuests = 0;

            double PricePerNight = 0.0;
            double TotalPrice = 0.0;
            double DepositPaid = 0.0;

            BookingStatus Status = BookingStatus::Pending;
            std::string CancellationReason;

            bool operator<(const Booking &other) const
            {
                return ID < other.ID;
            }
        };

        struct Stay
        {
            std::string ID;

            std::string BookingID;
            std::string CustomerID;
            RoomKey Room;
            IDList GuestIDs;

            std::string ActualCheckIn;
            std::string ActualCheckOut;

            StayStatus Status = StayStatus::Active;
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

            double RoomCharge = 0.0;
            double ServiceCharge = 0.0;
            double Discount = 0.0;
            double Tax = 0.0;
            double TotalAmount = 0.0;

            InvoiceStatus Status = InvoiceStatus::Unpaid;
        };

        struct Payment
        {
            std::string ID;

            std::string InvoiceID;

            double Amount = 0.0;

            std::string PaymentDate;
            std::string PaymentMethod;
            std::string TransactionReference;

            PaymentType Type = PaymentType::Charge;
            std::string RelatedPaymentID;
            std::string Reason;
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
            RoomKey Room;

            std::string RequestDate;
            std::string CheckInDate;
            std::string CheckOutDate;
            int NumberOfGuests = 1;
            int Priority = 3;

            std::string SpecialRequirements;
            VIPRequestStatus Status = VIPRequestStatus::Pending;

            std::string ApprovedBy;
            std::string ProcessingNote;
        };

        // struct OperationRecord
        // {
        //     // TODO: Thong tin thao tac de hoan tac
        // };

        // ============================================================
        //                  SHARED APPLICATION DATA
        // ============================================================

        using CustomerList = structure::SingleLinkedList<Customer>;
        using RoomList = structure::AvlTree<Room>;
        using RoomTypeList = structure::SingleLinkedList<RoomType>;
        using BookingList = structure::AvlTree<Booking>;
        using StayList = structure::SingleLinkedList<Stay>;
        // using ServiceList = structure::SingleLinkedList<Service>;
        // using ServiceUsageList = structure::SingleLinkedList<ServiceUsage>;
        using InvoiceList = structure::SingleLinkedList<Invoice>;
        using PaymentList = structure::SingleLinkedList<Payment>;
        using CleaningRequestList = structure::SingleLinkedList<CleaningRequest>;
        using MaintenanceRequestList = structure::SingleLinkedList<MaintenanceRequest>;
        using VIPBookingRequestList = structure::SingleLinkedList<VIPBookingRequest>;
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
