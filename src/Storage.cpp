#include "data/Storage.hpp"

#include <fstream>
#include <iomanip>
#include <vector>

namespace hotel
{
    namespace storage
    {
        bool Storage::Load(data::SharedData &sharedData, std::string &error)
        {
            auto f1 = LoadCustomers(sharedData.customers, error);
            auto f2 = LoadRooms(sharedData.rooms, error);
            auto f3 = LoadRoomTypes(sharedData.roomTypes, error);
            auto f4 = LoadBookings(sharedData.bookings, error);
            auto f5 = LoadStay(sharedData.stays, error);
            // bool LoadService(vector<Customer>& customers);
            // bool LoadServiceUsage(vector<Customer>& customers);
            auto f6 = LoadInvoices(sharedData.invoices, error);
            // auto f7 = LoadCleaningRequests(sharedData.cleaningRequests, error);
            // auto f8 = LoadMaintenanceRequests(sharedData.maintenanceRequests, error);
            auto f9 = LoadVIPBookingRequests(sharedData.vipBookingRequests, error);
            return f1 && f2 && f3 && f4 && f5 && f6 && f9;
        }

        bool Storage::Save(const data::SharedData &sharedData, std::string &error)
        {
            auto f1 = SaveCustomers(sharedData.customers, error);
            auto f2 = SaveRooms(sharedData.rooms, error);
            auto f3 = SaveRoomTypes(sharedData.roomTypes, error);
            auto f4 = SaveBookings(sharedData.bookings, error);
            auto f5 = SaveStay(sharedData.stays, error);
            // bool LoadService(vector<Customer>& customers);
            // bool LoadServiceUsage(vector<Customer>& customers);
            auto f6 = SaveInvoices(sharedData.invoices, error);
            // auto f7 = SaveCleaningRequests(sharedData.cleaningRequests, error);
            // auto f8 = SaveMaintenanceRequests(sharedData.maintenanceRequests, error);
            auto f9 = SaveVIPBookingRequests(sharedData.vipBookingRequests, error);
            return f1 && f2 && f3 && f4 && f5 && f6 && f9;
        }
        bool LoadCustomers(CustomerList &Customers, std::string &error) {}
        bool LoadRooms(RoomList &Rooms, std::string &error) {}
        bool LoadRoomTypes(RoomTypeList &RoomTypes, std::string &error) {}
        bool LoadBookings(BookingList &Bookings, std::string &error) {}
        bool LoadStay(StayList &Stay, std::string &error) {}
        // bool LoadService(vector<Customer>& customers);
        // bool LoadServiceUsage(vector<Customer>& customers);
        bool LoadInvoices(InvoiceList &Invoices, std::string &error) {}
        // bool LoadCleaningRequests(CleaningRequestList &CleaningRequests, std::string &error) {}
        // bool LoadMaintenanceRequests(MaintenanceRequestList &MaintenanceRequests, std::string &error) {}
        bool LoadVIPBookingRequests(VIPBookingRequestList &VIPBookingRequests, std::string &error) {}

        bool SaveCustomers(const CustomerList &Customers, std::string &error) {}
        bool SaveRooms(const RoomList &Rooms, std::string &error) {}
        bool SaveRoomTypes(const RoomTypeList &RoomTypes, std::string &error) {}
        bool SaveBookings(const BookingList &Bookings, std::string &error) {}
        bool SaveStay(const StayList &Stay, std::string &error) {}
        // bool LoadService(vector<Customer>& customers);
        // bool LoadServiceUsage(vector<Customer>& customers);
        bool SaveInvoices(const InvoiceList &Invoices, std::string &error) {}
        bool SaveCleaningRequests(const CleaningRequestList &CleaningRequests, std::string &error) {}
        // bool SaveMaintenanceRequests(const MaintenanceRequestList &MaintenanceRequests, std::string &error) {}
        bool SaveVIPBookingRequests(const VIPBookingRequestList &VIPBookingRequests, std::string &error) {}
    }
}