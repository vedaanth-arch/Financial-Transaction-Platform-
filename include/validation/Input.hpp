#pragma once
#include "core/Money.hpp"
#include <optional>
#include <string>

std::string trim(const std::string& text);
bool validPin(const std::string& pin);
std::optional<MinorUnits> parseINR(const std::string& text);
bool validAccountId(const std::string& id);
