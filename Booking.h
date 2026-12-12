#pragma once
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include "Date.h"
#include "Money.h"
#include "Observer.h"
#include "Reservation.h"
#include "Room.h"
#include "Strategies.h"

class Booking : public Subject {
public:
    Booking(int id, std::string guest, Room& room, const Date& checkIn, const Date& checkOut,
            std::unique_ptr<Reservation> reservation,
            std::shared_ptr<PricingStrategy> pricing)
        : id_(id), guest_(std::move(guest)), room_(room), checkIn_(checkIn), checkOut_(checkOut),
          reservation_(std::move(reservation)), pricing_(std::move(pricing)) {}

    int                getId()       const { return id_; }
    const std::string& getGuest()    const { return guest_; }
    Room&              getRoom()     const { return room_; }
    const Date&        getCheckIn()  const { return checkIn_; }
    const Date&        getCheckOut() const { return checkOut_; }
    int                getNights()   const { return nightsBetween(checkIn_, checkOut_); }
    BookingStatus      getStatus()   const { return status_; }
    std::string        getDetails()  const { return reservation_->getDescription(); }
    std::string        getPricingName() const { return pricing_->getName(); }

    double getSubtotal() const { return reservation_->getCost(); }
    double getTotal()    const { return pricing_->apply(reservation_->getCost()); }

    bool isActive() const {
        return status_ == BookingStatus::Pending || status_ == BookingStatus::Confirmed ||
               status_ == BookingStatus::CheckedIn;
    }

    bool overlaps(const Date& checkIn, const Date& checkOut) const {
        return checkIn < checkOut_ && checkIn_ < checkOut;
    }

    void setStatus(BookingStatus newStatus) {
        BookingStatus old = status_;
        status_ = newStatus;
        notify({id_, guest_, room_.getNumber(), getTotal(), checkIn_, checkOut_, old, newStatus});
    }

    std::string summary() const {
        std::ostringstream out;
        out << "Booking #" << id_ << "\n"
            << "Guest     : " << guest_ << "\n"
            << "Check-in  : " << checkIn_.toString() << "\n"
            << "Check-out : " << checkOut_.toString() << "\n"
            << "Details   : " << reservation_->getDescription() << "\n"
            << "Subtotal  : " << money(getSubtotal()) << " EGP\n"
            << "Pricing   : " << pricing_->getName() << "\n"
            << "Total     : " << money(getTotal()) << " EGP\n"
            << "Status    : " << toString(status_) << "\n";
        return out.str();
    }

    void printSummary() const {
        std::cout << "\n----------------------------------------\n"
                  << summary()
                  << "----------------------------------------\n";
    }

private:
    int id_;
    std::string guest_;
    Room& room_;
    Date checkIn_;
    Date checkOut_;
    std::unique_ptr<Reservation> reservation_;
    std::shared_ptr<PricingStrategy> pricing_;
    BookingStatus status_ = BookingStatus::Pending;
};
