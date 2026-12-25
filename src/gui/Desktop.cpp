#include "gui/Desktop.hpp"
#include "validation/Input.hpp"
#include <FL/Fl.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Secret_Input.H>
#include <FL/fl_draw.H>
#include <algorithm>

namespace {
const auto ink = fl_rgb_color(19, 44, 53);
const auto muted = fl_rgb_color(72, 98, 108);
const auto teal = fl_rgb_color(0, 112, 96);
const auto mint = fl_rgb_color(222, 244, 237);
const auto paper = fl_rgb_color(247, 250, 249);
const auto line = fl_rgb_color(219, 230, 228);
const auto red = fl_rgb_color(162, 46, 31);

// Plain text labels keep names containing FLTK symbol codes literal.
class PlainText : public Fl_Box {
public:
    using Fl_Box::Fl_Box;
    void draw() override {
        fl_color(labelcolor());
        fl_font(labelfont(), labelsize());
        fl_draw(label(), x(), y(), w(), h(), align(), nullptr, 0);
    }
};

Fl_Box* text(int x, int y, int w, int h, const std::string& value,
             int size = 15, Fl_Color color = ink, bool bold = false) {
    auto* box = new PlainText(x, y, w, h);
    box->copy_label(value.c_str());
    box->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_CLIP | FL_ALIGN_TEXT_OVER_IMAGE);
    box->labelfont(bold ? FL_HELVETICA_BOLD : FL_HELVETICA);
    box->labelsize(size);
    box->labelcolor(color);
    return box;
}

void panel(int x, int y, int width, int height, Fl_Color fill) {
    auto* box = new Fl_Box(FL_FLAT_BOX, x, y, width, height, nullptr);
    box->color(fill);
}

// The side panel is purely decorative. It has no account state.
class Rail : public Fl_Box {
public:
    Rail() : Fl_Box(0, 0, 248, 640) {}
    void draw() override {
        fl_push_clip(x(), y(), w(), h());
        fl_color(ink);
        fl_rectf(x(), y(), w(), h());
        fl_color(fl_rgb_color(116, 232, 191));
        fl_rounded_rectf(30, 38, 38, 38, 11);
        fl_color(ink);
        fl_font(FL_HELVETICA_BOLD, 26);
        fl_draw(u8"₹", 41, 66);
        fl_color(FL_WHITE);
        fl_font(FL_HELVETICA_BOLD, 24);
        fl_draw("AnchorPay", 81, 67);
        // A family of offset rings evokes the ridges on the edge of a coin.
        for (int i = 0; i < 32; ++i) {
            fl_color(fl_rgb_color(35 + i, 116 + 3*i, 116 + 2*i));
            fl_arc(-125 + 5*i, 180 + 3*i, 326 - 4*i, 326 - 4*i, 0, 360);
        }
        fl_color(FL_WHITE);
        fl_font(FL_HELVETICA_BOLD, 16);
        fl_draw("Personal account", 30, 568);
        fl_font(FL_HELVETICA, 14);
        fl_color(fl_rgb_color(180, 214, 206));
        fl_draw("INR   /   On this Mac", 30, 593);
        fl_pop_clip();
    }
};

class Button : public Fl_Button {
public:
    Button(int x, int y, int w, const char* title, bool primary)
        : Fl_Button(x, y, w, 44, title) {
        color(primary ? teal : mint);
        labelcolor(primary ? FL_WHITE : teal);
        labelfont(FL_HELVETICA_BOLD);
        labelsize(15);
    }
    void draw() override {
        fl_color(value() ? fl_darker(color()) : color());
        fl_rounded_rectf(x(), y(), w(), h(), 9);
        draw_label();
        if (Fl::focus() == this) {
            fl_color(labelcolor());
            fl_rounded_rect(x()+4, y()+4, w()-8, h()-8, 6);
        }
    }
};

const char* title(Action action) {
    switch (action) {
        case Action::Deposit: return "Deposit";
        case Action::Withdrawal: return "Withdraw";
        case Action::Transfer: return "Transfer";
        case Action::OpeningDeposit: return "Opening deposit";
    }
    return "";
}

std::string description(const Transaction& tx, const std::string& owner) {
    if (tx.action == Action::Withdrawal) return "Withdrawal";
    if (tx.action != Action::Transfer) return title(tx.action);
    if (tx.debit.accountId == owner) return "To " + tx.credit.accountId;
    return "From " + tx.debit.accountId;
}
}

Desktop::Desktop(Accounts& store, bool firstRun)
    : Fl_Double_Window(916, 640, "AnchorPay"), bank(store) {
    color(paper);
    new Rail();
    end();
    login(firstRun);
}

void Desktop::beginPage() {
    if (page) {
        // FLTK must finish the current callback before deleting its button.
        page->hide();
        Fl::delete_widget(page);
    }
    identity = secret = amount = nullptr;
    message = nullptr;
    begin();
    page = new Fl_Group(248, 0, 668, 640);
    page->begin();
}

void Desktop::finishPage(Fl_Widget* focus) {
    page->end();
    end();
    if (focus) focus->take_focus();
    redraw();
}

void Desktop::button(int x, int y, int width, const char* label, Command command, bool primary) {
    auto* b = new Button(x, y, width, label, primary);
    // Each button carries a command. Only the visible page can submit it.
    b->callback([](Fl_Widget* widget, void*) {
        if (!widget->parent()->visible()) return;
        auto* app = static_cast<Desktop*>(widget->window());
        app->dispatch(static_cast<Command>(widget->argument()));
    });
    b->argument(static_cast<long>(command));
}

Fl_Input* Desktop::field(int y, const char* label, bool masked) {
    text(350, y, 464, 22, label, 14, ink, true);
    Fl_Input* input;
    if (masked) input = new Fl_Secret_Input(350, y+28, 464, 42);
    else input = new Fl_Input(350, y+28, 464, 42);
    input->box(FL_BORDER_BOX);
    input->textsize(17);
    input->textcolor(ink);
    input->selection_color(teal);
    input->maximum_size(100);
    input->tooltip(label);
    return input;
}

void Desktop::error(const std::string& value, Fl_Input* field) {
    message->copy_label(value.c_str());
    message->labelcolor(red);
    message->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_WRAP | FL_ALIGN_CLIP);
    if (field) {
        field->take_focus();
        field->insert_position(field->size(), 0);
    }
    redraw();
}

void Desktop::dispatch(Command cmd) {
    switch (cmd) {
        case Command::Register: signup(); break;
        case Command::Create: authenticate(true); break;
        case Command::Login: authenticate(false); break;
        case Command::Logout: login(); break;
        case Command::Home: activity(false); break;
        case Command::Deposit: form(Action::Deposit); break;
        case Command::Withdraw: form(Action::Withdrawal); break;
        case Command::Transfer: form(Action::Transfer); break;
        case Command::Review: review(); break;
        case Command::Confirm: submit(); break;
        case Command::Edit: form(action, true); break;
        case Command::History: offset = 0; activity(true); break;
        case Command::Older: offset += 6; activity(true); break;
        case Command::Newer: offset -= 6; activity(true); break;
    }
}

void Desktop::login(bool firstRun) {
    owner.clear();
    pin.clear();
    profile = {};
    recipient.clear();
    recipientLabel.clear();
    pending = 0;
    beginPage();
    text(350, 76, 464, 52, "Welcome to AnchorPay", 34, ink, true);
    text(350, 132, 464, 28, "Sign in to your account on this Mac.", 16, muted);
    identity = field(194, "Account ID   (e.g. ACC1001)");
    secret = field(284, "4-digit PIN", true);
    message = text(350, 360, 464, 48, firstRun ? "New account file created. Create your first account below." : "", 14, teal);
    button(350, 420, 464, "Log in", Command::Login, true);
    button(350, 480, 464, "Create account", Command::Register);
    finishPage(identity);
}

void Desktop::signup() {
    beginPage();
    text(350, 55, 464, 54, "Create account", 32, ink, true);
    text(350, 108, 464, 28, "Your account ID will be generated automatically.", 16, muted);
    identity = field(160, "Your name");
    amount = field(248, u8"Opening deposit in ₹   (optional)");
    secret = field(336, "Choose a 4-digit PIN", true);
    message = text(350, 412, 464, 50, "", 14);
    button(350, 472, 464, "Open account", Command::Create, true);
    button(350, 530, 464, "Back to login", Command::Logout);
    finishPage(identity);
}

void Desktop::authenticate(bool creating) {
    const auto nameOrId = trim(identity->value());
    const std::string digits = secret->value();
    if (creating && nameOrId.empty()) return error("Enter your name.", identity);
    if (!creating && !validAccountId(nameOrId))
        return error("Enter an account ID such as ACC1001.", identity);
    if (!validPin(digits)) return error("Your PIN must contain exactly four digits.", secret);
    if (creating) {
        auto result = bank.create(nameOrId, digits, amount->value());
        if (result.id.empty()) return error(result.error, amount);
        owner = result.id;
    } else {
        owner = nameOrId;
    }
    auto account = bank.unlock(owner, digits);
    secret->value("");
    if (!account) return error("Check your account ID and PIN. After three wrong PINs, wait 30 seconds.", secret);
    // The core requires a PIN per operation. Keep it only during this session.
    pin = digits;
    profile = *account;
    if (creating) accountCreated();
    else activity(false);
}

void Desktop::accountCreated() {
    beginPage();
    text(350, 112, 464, 44, "Account created", 31, ink, true);
    text(350, 173, 464, 26, "Save this account ID for your next login.", 16, muted);
    panel(350, 228, 464, 142, mint);
    text(374, 246, 416, 57, owner, 36, teal, true);
    text(374, 309, 416, 36, "Opening balance    " + formatINR(profile.balance), 17);
    button(350, 416, 464, "Go to dashboard", Command::Home, true);
    button(350, 474, 464, "Log out", Command::Logout);
    finishPage(nullptr);
}

void Desktop::activity(bool full) {
    auto history = bank.history(owner, pin);
    if (!history) {
        login();
        return error("Please sign in again.");
    }
    const auto& rows = *history;
    // History is chronological and contains the balance after each posting.
    profile.balance = rows.empty() ? 0 : rows.back().balanceAfter;
    beginPage();
    text(286, 30, 440, 45, full ? "Transaction history" : "Hello, " + profile.name, 28, ink, true);
    text(286, 74, 410, 22, owner, 15, muted);
    button(750, 40, 128, full ? "Dashboard" : "Log out", full ? Command::Home : Command::Logout);

    if (!full) {
        panel(286, 114, 592, 116, ink);
        text(310, 126, 538, 28, "Available balance", 15, mint);
        text(310, 155, 538, 56, formatINR(profile.balance), 35, FL_WHITE, true);
        button(286, 249, 140, "Deposit", Command::Deposit, true);
        button(437, 249, 140, "Withdraw", Command::Withdraw);
        button(588, 249, 140, "Transfer", Command::Transfer);
        button(739, 249, 139, "History", Command::History);
        text(286, 314, 500, 38, "Recent transactions", 20, ink, true);
        offset = 0;
    }

    const int top = full ? 126 : 360;
    if (rows.empty()) text(286, top, 592, 40, "No transactions yet. Make a deposit to get started.", 16, muted);
    const std::size_t count = full ? 6 : 4;
    for (std::size_t i = 0; i < count && offset+i < rows.size(); ++i) {
        const auto& row = rows[rows.size()-1-offset-i];
        const auto& tx = row.transaction;
        const bool incoming = tx.credit.accountId == owner;
        const int y = top + int(i)*66;
        panel(286, y, 592, 1, line);
        text(286, y+6, 280, 26, description(tx, owner), 16, ink, true);
        text(286, y+32, 280, 23, tx.id, 13, muted);
        const auto amountText = (incoming ? "+" : "-") + formatINR(tx.debit.amount);
        auto* change = text(566, y+6, 312, 26, amountText, 16, incoming ? teal : ink, true);
        change->align(FL_ALIGN_RIGHT | FL_ALIGN_INSIDE);
        auto* balance = text(566, y+32, 312, 23, "Balance " + formatINR(row.balanceAfter), 13, muted);
        balance->align(FL_ALIGN_RIGHT | FL_ALIGN_INSIDE);
    }
    if (full && offset > 0) button(286, 550, 140, "Newer", Command::Newer);
    if (full && offset+count < rows.size()) button(738, 550, 140, "Older", Command::Older);
    finishPage(nullptr);
}

void Desktop::form(Action type, bool editing) {
    action = type;
    beginPage();
    text(350, 64, 464, 52, title(type), 32, ink, true);
    text(350, 124, 464, 32, "Available    " + formatINR(profile.balance), 18, teal, true);
    if (type == Action::Transfer) {
        identity = field(184, "Recipient account ID");
        if (editing) identity->value(recipient.c_str());
    }
    amount = field(identity ? 278 : 208, u8"Amount in ₹   (e.g. 125.50)");
    if (editing) {
        // Remove the UTF-8 rupee symbol to get editable decimal text.
        auto decimal = formatINR(pending).substr(std::string(u8"₹").size());
        amount->value(decimal.c_str());
    }
    message = text(350, 358, 464, 56, "", 14);
    button(350, 430, 464, "Review", Command::Review, true);
    button(350, 488, 464, "Cancel", Command::Home);
    finishPage(identity ? identity : amount);
}

void Desktop::review() {
    const auto parsed = parseINR(amount->value());
    if (!parsed || *parsed <= 0)
        return error("Enter an amount above zero with up to two decimal places.", amount);
    if (action != Action::Deposit && *parsed > profile.balance)
        return error("Insufficient balance. Enter a smaller amount.", amount);
    if (action == Action::Transfer) {
        recipient = trim(identity->value());
        if (!validAccountId(recipient)) return error("Enter an ID such as ACC1002.", identity);
        if (recipient == owner) return error("Choose a different account.", identity);
        auto name = bank.recipientName(owner, pin, recipient);
        if (!name) return error("Recipient not found. Check the account ID.", identity);
        recipientLabel = *name;
    }
    pending = *parsed;
    beginPage();
    text(350, 62, 464, 50, "Review transaction", 30, ink, true);
    text(350, 133, 464, 30, std::string(title(action)) + "   /   " + owner, 17, muted);
    text(350, 170, 464, 56, formatINR(pending), 32, teal, true);
    if (action == Action::Transfer) {
        text(350, 238, 464, 32, "To   " + recipient, 18, ink, true);
        text(350, 277, 464, 30, recipientLabel, 18);
    }
    message = text(350, 320, 464, 62, "Check the details before confirming.", 15, muted);
    // Keep Confirm away from the previous Review button to prevent double-clicks.
    button(350, 389, 464, "Edit details", Command::Edit);
    button(350, 453, 464, "Cancel", Command::Home);
    button(350, 535, 464, "Confirm", Command::Confirm, true);
    finishPage(nullptr);
}

void Desktop::submit() {
    Outcome outcome;
    switch (action) {
        case Action::Deposit: outcome = bank.deposit(owner, pin, pending); break;
        case Action::Withdrawal: outcome = bank.withdraw(owner, pin, pending); break;
        case Action::Transfer: outcome = bank.transfer(owner, pin, recipient, pending); break;
        case Action::OpeningDeposit: return;
    }
    if (!outcome.receipt) return error(outcome.error);
    receipt(*outcome.receipt);
}

void Desktop::receipt(const Receipt& result) {
    const auto& tx = result.transaction;
    profile.balance = result.balanceAfter;
    beginPage();
    text(350, 74, 464, 48, "Transaction successful", 30, teal, true);
    text(350, 132, 464, 26, tx.id, 16, muted);
    panel(350, 185, 464, 205, FL_WHITE);
    text(370, 199, 424, 34, description(tx, owner), 18, ink, true);
    text(370, 236, 424, 54, formatINR(tx.debit.amount), 30, ink, true);
    text(370, 301, 424, 28, "Account   " + owner, 15, muted);
    text(370, 337, 424, 30, "Available   " + formatINR(result.balanceAfter), 17, teal, true);
    button(350, 436, 464, "Dashboard", Command::Home, true);
    button(350, 494, 464, "History", Command::History);
    finishPage(nullptr);
}
