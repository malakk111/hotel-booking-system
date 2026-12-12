#pragma once
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "Booking.h"
#include "Date.h"
#include "Money.h"
#include "Observer.h"
#include "RoomFactory.h"
#include "Strategies.h"

// Singleton pattern
class HotelManager {
public:
    static HotelManager& getInstance() {
        static HotelManager instance;
        return instance;
    }
    HotelManager(const HotelManager&)            = delete;
    HotelManager& operator=(const HotelManager&) = delete;

    bool addRoom(const std::string& type, int number, const std::string& view) {
        auto it = factories_.find(type);
        if (it == factories_.end() || findRoom(number)) return false;
        rooms_.push_back(it->second->createRoom(number, view));
        return true;
    }

    void addDefaultRooms() {
        addRoom("Single", 101, "City view");
        addRoom("Single", 102, "Garden view");
        addRoom("Single", 103, "Pool view");
        addRoom("Double", 201, "Garden view");
        addRoom("Double", 202, "Nile view");
        addRoom("Double", 203, "Pool view");
        addRoom("Suite",  301, "Nile view");
        addRoom("Suite",  302, "Panoramic Nile view from the top floor");
    }

    Room* findRoom(int number) const {
        for (const auto& r : rooms_)
            if (r->getNumber() == number) return r.get();
        return nullptr;
    }

    const std::vector<std::unique_ptr<Room>>& getRooms() const { return rooms_; }

    const Booking* findConflict(int roomNumber, const Date& checkIn, const Date& checkOut) const {
        for (const auto& b : bookings_)
            if (b->getRoom().getNumber() == roomNumber && b->isActive() && b->overlaps(checkIn, checkOut))
                return b.get();
        return nullptr;
    }

    bool isRoomAvailable(int roomNumber, const Date& checkIn, const Date& checkOut) const {
        return findRoom(roomNumber) && !findConflict(roomNumber, checkIn, checkOut);
    }

    int countAvailableRooms(const Date& checkIn, const Date& checkOut) const {
        int n = 0;
        for (const auto& r : rooms_)
            if (!findConflict(r->getNumber(), checkIn, checkOut)) ++n;
        return n;
    }

    bool isOccupied(int roomNumber) const {
        for (const auto& b : bookings_)
            if (b->getRoom().getNumber() == roomNumber && b->getStatus() == BookingStatus::CheckedIn)
                return true;
        return false;
    }

    void listRooms() const {
        std::cout << "\n" << std::left << std::setw(8) << "Room" << std::setw(10) << "Type"
                  << std::setw(10) << "Guests" << std::setw(16) << "Price/night" << "Right now\n"
                  << "------------------------------------------------------\n";
        for (const auto& r : rooms_) {
            std::cout << std::left << std::setw(8) << r->getNumber() << std::setw(10) << r->getType()
                      << std::setw(10) << r->getCapacity()
                      << std::setw(16) << (money(r->getPricePerNight()) + " EGP")
                      << (isOccupied(r->getNumber()) ? "Occupied" : "Vacant") << "\n"
                      << "        " << r->getDescription() << "\n";
        }
    }

    int countOccupied() const {
        int n = 0;
        for (const auto& b : bookings_) if (b->getStatus() == BookingStatus::CheckedIn) ++n;
        return n;
    }

    int countActiveBookings() const {
        int n = 0;
        for (const auto& b : bookings_) if (b->isActive()) ++n;
        return n;
    }

    int countArrivals(const Date& day) const {
        int n = 0;
        for (const auto& b : bookings_)
            if (b->getCheckIn() == day &&
                (b->getStatus() == BookingStatus::Confirmed || b->getStatus() == BookingStatus::Pending)) ++n;
        return n;
    }

    double totalRevenue() const {
        double sum = 0;
        for (const auto& b : bookings_) {
            BookingStatus s = b->getStatus();
            if (s == BookingStatus::Confirmed || s == BookingStatus::CheckedIn || s == BookingStatus::CheckedOut)
                sum += b->getTotal();
        }
        return sum;
    }

    const Booking* nextBooking(int roomNumber, const Date& from) const {
        const Booking* best = nullptr;
        for (const auto& b : bookings_)
            if (b->getRoom().getNumber() == roomNumber && b->isActive() && b->getCheckOut() > from &&
                (!best || b->getCheckIn() < best->getCheckIn()))
                best = b.get();
        return best;
    }

    void listRoomsForDates(const Date& checkIn, const Date& checkOut) const {
        std::cout << "\nRooms from " << checkIn.toString() << " to " << checkOut.toString()
                  << " (" << nightsBetween(checkIn, checkOut) << " night(s)):\n"
                  << std::left << std::setw(8) << "Room" << std::setw(10) << "Type"
                  << std::setw(10) << "Guests" << std::setw(16) << "Price/night" << "Status\n"
                  << "----------------------------------------------------------------------\n";
        for (const auto& r : rooms_) {
            const Booking* c = findConflict(r->getNumber(), checkIn, checkOut);
            std::cout << std::left << std::setw(8) << r->getNumber() << std::setw(10) << r->getType()
                      << std::setw(10) << r->getCapacity()
                      << std::setw(16) << (money(r->getPricePerNight()) + " EGP");
            if (c) std::cout << "Booked (" << c->getCheckIn().toString() << " to "
                             << c->getCheckOut().toString() << ")\n";
            else   std::cout << "Available\n";
        }
    }

    Booking* createBooking(const std::string& guest, Room& room, const Date& checkIn, const Date& checkOut,
                           std::unique_ptr<Reservation> reservation,
                           std::shared_ptr<PricingStrategy> pricing) {
        if (nightsBetween(checkIn, checkOut) < 1) return nullptr;
        if (findConflict(room.getNumber(), checkIn, checkOut)) return nullptr;
        auto booking = std::make_unique<Booking>(nextId_++, guest, room, checkIn, checkOut,
                                                 std::move(reservation), std::move(pricing));
        for (const auto& o : observers_) booking->attach(o);
        bookings_.push_back(std::move(booking));
        return bookings_.back().get();
    }

    Booking* findBooking(int id) const {
        for (const auto& b : bookings_)
            if (b->getId() == id) return b.get();
        return nullptr;
    }

    const std::vector<std::unique_ptr<Booking>>& getBookings() const { return bookings_; }

    bool confirmBooking(int id, const PaymentStrategy& payment) {
        Booking* b = findBooking(id);
        if (!b || b->getStatus() != BookingStatus::Pending) return false;
        std::cout << "Paying with " << payment.getName() << "...\n";
        payment.pay(b->getTotal());
        b->setStatus(BookingStatus::Confirmed);
        return true;
    }

    bool checkIn(int id) {
        Booking* b = findBooking(id);
        if (!b || b->getStatus() != BookingStatus::Confirmed) return false;
        b->setStatus(BookingStatus::CheckedIn);
        return true;
    }

    bool checkOut(int id) {
        Booking* b = findBooking(id);
        if (!b || b->getStatus() != BookingStatus::CheckedIn) return false;
        b->setStatus(BookingStatus::CheckedOut);
        return true;
    }

    bool cancelBooking(int id) {
        Booking* b = findBooking(id);
        if (!b) return false;
        BookingStatus s = b->getStatus();
        if (s != BookingStatus::Pending && s != BookingStatus::Confirmed) return false;
        b->setStatus(BookingStatus::Cancelled);
        return true;
    }

    void listBookings() const {
        if (bookings_.empty()) { std::cout << "\nNo bookings yet.\n"; return; }
        std::cout << "\n" << std::left << std::setw(5) << "ID" << std::setw(16) << "Guest"
                  << std::setw(7) << "Room" << std::setw(13) << "Check-in" << std::setw(13) << "Check-out"
                  << std::setw(13) << "Total (EGP)" << "Status\n"
                  << "--------------------------------------------------------------------------\n";
        for (const auto& b : bookings_) {
            std::cout << std::left << std::setw(5) << b->getId() << std::setw(16) << b->getGuest()
                      << std::setw(7) << b->getRoom().getNumber()
                      << std::setw(13) << b->getCheckIn().toString()
                      << std::setw(13) << b->getCheckOut().toString()
                      << std::setw(13) << money(b->getTotal())
                      << toString(b->getStatus()) << "\n";
        }
    }

private:
    HotelManager() {
        factories_["Single"] = std::make_unique<SingleRoomFactory>();
        factories_["Double"] = std::make_unique<DoubleRoomFactory>();
        factories_["Suite"]  = std::make_unique<SuiteRoomFactory>();

        observers_.push_back(std::make_shared<GuestNotifier>());
        observers_.push_back(std::make_shared<HousekeepingDepartment>());
        observers_.push_back(std::make_shared<AccountingDepartment>());
    }

    std::map<std::string, std::unique_ptr<RoomFactory>> factories_;
    std::vector<std::unique_ptr<Room>>                  rooms_;
    std::vector<std::unique_ptr<Booking>>               bookings_;
    std::vector<std::shared_ptr<BookingObserver>>       observers_;
    int nextId_ = 1;
};
