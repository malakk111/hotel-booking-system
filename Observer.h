#pragma once
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "Date.h"
#include "Money.h"

// Observer pattern

enum class BookingStatus { Pending, Confirmed, CheckedIn, CheckedOut, Cancelled };

inline std::string toString(BookingStatus s) {
    switch (s) {
        case BookingStatus::Pending:    return "Pending";
        case BookingStatus::Confirmed:  return "Confirmed";
        case BookingStatus::CheckedIn:  return "Checked in";
        case BookingStatus::CheckedOut: return "Checked out";
        case BookingStatus::Cancelled:  return "Cancelled";
    }
    return "Unknown";
}

struct BookingEvent {
    int           bookingId;
    std::string   guestName;
    int           roomNumber;
    double        totalCost;
    Date          checkIn;
    Date          checkOut;
    BookingStatus oldStatus;
    BookingStatus newStatus;
};

// Observer interface
class BookingObserver {
public:
    virtual ~BookingObserver() = default;
    virtual void update(const BookingEvent& e) = 0;
};

// Subject
class Subject {
public:
    virtual ~Subject() = default;
    void attach(std::shared_ptr<BookingObserver> o) { observers_.push_back(std::move(o)); }
    void detach(const std::shared_ptr<BookingObserver>& o) {
        observers_.erase(std::remove(observers_.begin(), observers_.end(), o), observers_.end());
    }

protected:
    void notify(const BookingEvent& e) const {
        for (const auto& o : observers_) o->update(e);
    }

private:
    std::vector<std::shared_ptr<BookingObserver>> observers_;
};

class GuestNotifier : public BookingObserver {
public:
    void update(const BookingEvent& e) override {
        std::cout << "  [Guest SMS]     Dear " << e.guestName << ", your booking #" << e.bookingId
                  << " (Room " << e.roomNumber << ", " << e.checkIn.toString() << " to "
                  << e.checkOut.toString() << ") is now: " << toString(e.newStatus) << "\n";
    }
};

class HousekeepingDepartment : public BookingObserver {
public:
    void update(const BookingEvent& e) override {
        switch (e.newStatus) {
            case BookingStatus::Confirmed:
                std::cout << "  [Housekeeping]  Prepare Room " << e.roomNumber << " for arrival on "
                          << e.checkIn.toString() << ".\n"; break;
            case BookingStatus::CheckedOut:
                std::cout << "  [Housekeeping]  Room " << e.roomNumber << " needs cleaning.\n"; break;
            case BookingStatus::Cancelled:
                std::cout << "  [Housekeeping]  Room " << e.roomNumber << " is free again from "
                          << e.checkIn.toString() << " to " << e.checkOut.toString() << ".\n"; break;
            default: break;
        }
    }
};

class AccountingDepartment : public BookingObserver {
public:
    void update(const BookingEvent& e) override {
        std::cout << std::fixed << std::setprecision(2);
        if (e.newStatus == BookingStatus::Confirmed) {
            revenue_ += e.totalCost;
            std::cout << "  [Accounting]    Recorded payment of " << money(e.totalCost)
                      << " EGP. Total revenue: " << money(revenue_) << " EGP\n";
        } else if (e.newStatus == BookingStatus::Cancelled && e.oldStatus == BookingStatus::Confirmed) {
            revenue_ -= e.totalCost;
            std::cout << "  [Accounting]    Refunded " << money(e.totalCost)
                      << " EGP. Total revenue: " << money(revenue_) << " EGP\n";
        }
    }

private:
    double revenue_ = 0.0;
};
