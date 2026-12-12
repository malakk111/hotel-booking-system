#pragma once
#include <iostream>
#include <iomanip>
#include <string>
#include "Money.h"

// Strategy pattern

class PricingStrategy {
public:
    virtual ~PricingStrategy() = default;
    virtual double      apply(double subtotal) const = 0;
    virtual std::string getName()              const = 0;
};

class RegularPricing : public PricingStrategy {
public:
    double      apply(double subtotal) const override { return subtotal; }
    std::string getName()              const override { return "Regular customer"; }
};

class LoyaltyMemberPricing : public PricingStrategy {
public:
    static constexpr double DISCOUNT = 0.15;
    double      apply(double subtotal) const override { return subtotal * (1.0 - DISCOUNT); }
    std::string getName()              const override { return "Loyalty member (-15%)"; }
};

class PaymentStrategy {
public:
    virtual ~PaymentStrategy() = default;
    virtual void        pay(double amount) const = 0;
    virtual std::string getName()          const = 0;
};

class CashPayment : public PaymentStrategy {
public:
    void pay(double amount) const override {
        std::cout << "  Received " << money(amount)
                  << " EGP in cash at the reception desk.\n";
    }
    std::string getName() const override { return "Cash"; }
};

class CreditCardPayment : public PaymentStrategy {
public:
    void pay(double amount) const override {
        std::cout << "  Charged " << money(amount)
                  << " EGP to credit card (simulated).\n";
    }
    std::string getName() const override { return "Credit card"; }
};

class MobileWalletPayment : public PaymentStrategy {
public:
    void pay(double amount) const override {
        std::cout << "  Transferred " << money(amount)
                  << " EGP via mobile wallet (simulated).\n";
    }
    std::string getName() const override { return "Mobile wallet"; }
};
