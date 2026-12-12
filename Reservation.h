#pragma once
#include <memory>
#include <string>
#include "Date.h"
#include "Room.h"

// Decorator pattern

// Component
class Reservation {
public:
    virtual ~Reservation() = default;
    virtual std::string getDescription() const = 0;
    virtual double      getCost()        const = 0;
    virtual int         getNights()      const = 0;
};

// Concrete component
class BasicReservation : public Reservation {
public:
    BasicReservation(const Room& room, const Date& checkIn, const Date& checkOut)
        : room_(room), checkIn_(checkIn), checkOut_(checkOut) {}

    std::string getDescription() const override {
        return room_.getType() + " Room #" + std::to_string(room_.getNumber()) +
               " x " + std::to_string(getNights()) + " night(s)";
    }
    double getCost()   const override { return room_.getPricePerNight() * getNights(); }
    int    getNights() const override { return nightsBetween(checkIn_, checkOut_); }

private:
    const Room& room_;
    Date checkIn_;
    Date checkOut_;
};

// Decorator
class ServiceDecorator : public Reservation {
public:
    explicit ServiceDecorator(std::unique_ptr<Reservation> inner) : inner_(std::move(inner)) {}
    std::string getDescription() const override { return inner_->getDescription(); }
    double      getCost()        const override { return inner_->getCost(); }
    int         getNights()      const override { return inner_->getNights(); }

protected:
    std::unique_ptr<Reservation> inner_;
};

// Concrete decorators
class BreakfastDecorator : public ServiceDecorator {
public:
    static constexpr double PRICE_PER_NIGHT = 450.0;
    using ServiceDecorator::ServiceDecorator;
    std::string getDescription() const override { return inner_->getDescription() + " + Breakfast"; }
    double getCost() const override { return inner_->getCost() + PRICE_PER_NIGHT * getNights(); }
};

class SpaDecorator : public ServiceDecorator {
public:
    static constexpr double PRICE = 1200.0;
    using ServiceDecorator::ServiceDecorator;
    std::string getDescription() const override { return inner_->getDescription() + " + Spa"; }
    double getCost() const override { return inner_->getCost() + PRICE; }
};

class AirportPickupDecorator : public ServiceDecorator {
public:
    static constexpr double PRICE = 900.0;
    using ServiceDecorator::ServiceDecorator;
    std::string getDescription() const override { return inner_->getDescription() + " + Airport pickup"; }
    double getCost() const override { return inner_->getCost() + PRICE; }
};

class LateCheckoutDecorator : public ServiceDecorator {
public:
    static constexpr double PRICE = 600.0;
    using ServiceDecorator::ServiceDecorator;
    std::string getDescription() const override { return inner_->getDescription() + " + Late checkout"; }
    double getCost() const override { return inner_->getCost() + PRICE; }
};
