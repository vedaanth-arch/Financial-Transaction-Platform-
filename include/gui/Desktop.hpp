#pragma once
#include "core/Accounts.hpp"
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Box.H>

// Every screen lives in a group. Changing screens replaces the group,
// so old fields and buttons cannot be used after logout or confirmation.
class Desktop : public Fl_Double_Window {
public:
    explicit Desktop(Accounts& store, bool firstRun = false);
private:
    Accounts& bank;
    Fl_Group* page = nullptr;
    Fl_Input *identity = nullptr, *secret = nullptr, *amount = nullptr;
    Fl_Box* message = nullptr;
    std::string owner, pin, recipient, recipientLabel;
    AccountView profile{};
    Action action = Action::Deposit;
    MinorUnits pending = 0;
    std::size_t offset = 0;

    // Small named actions keep the UI independent of button wording.
    enum class Command { Login, Register, Create, Home, Logout, Deposit, Withdraw,
                         Transfer, Review, Confirm, Edit, History, Older, Newer };
    void beginPage();
    void finishPage(Fl_Widget* focus);
    void button(int x, int y, int width, const char* text, Command command, bool primary = false);
    Fl_Input* field(int y, const char* title, bool masked = false);
    void error(const std::string& text, Fl_Input* field = nullptr);
    void dispatch(Command command);
    void login(bool firstRun = false);
    void signup();
    void authenticate(bool creating);
    void accountCreated();
    void activity(bool full);
    void form(Action type, bool editing = false);
    void review();
    void submit();
    void receipt(const Receipt& result);
};
