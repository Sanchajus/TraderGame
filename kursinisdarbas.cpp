#include <iostream>
#include <map>
#include <vector>
#include <string>
#include <iomanip>
#include <set>
#include <ctime>
#include <stdexcept>
#include <cstdlib>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

// -- helpers ------------------------------------------------
void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}
void setColor(int color) {
#ifdef _WIN32
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), color);
#endif
}

void printLine(char c = '-', int width = 50) {
    setColor(1);
    cout << string(width, c) << endl;
    setColor(7);
}

void printHeader(const string& title) {
    setColor(1);
    printLine('=');
    int padding = (50 - (int)title.size()) / 2;
    cout << string(padding, ' ') << title << endl;
    printLine('=');
    setColor(7);
}

void pausePrompt() {
    cout << "\nSpauskite Enter, kad testumete...";
    cin.ignore();
    cin.get();
}

// -- classes ------------------------------------------------
class Item {
    string name;
    double basePrice = 0.0;
    int weight = 0;
    bool isLegal = true;
public:
    Item() : name("nezinoma"), basePrice(0.0), weight(0), isLegal(true) {}
    Item(string n, double price, int w, bool legal) : name(n), basePrice(price), weight(w), isLegal(legal) {}

    string getName() const { return name; }
    double getBasePrice() const { return basePrice; }
    int getWeight() const { return weight; }

    void print() const {
        cout << name << " - " << basePrice << "g";
    }
};

struct marketListing {
    Item item;
    double buyprice = 0.0;
    double sellprice = 0.0;
    int quantity = 0;
    int maxquantity = 0;
    bool isLegal = true;
};

struct inventoryListing {
    Item item;
    int quantity = 0;
    double boughtAt = 0.0;
    int daysleft = -1;
    bool isLegal = true;
};

class Town {
    string name;
public:
    map<string, int> connections;
    map<string, marketListing> market;

    Town(string n) : name(n) {}

    string retrieveTown() const { return name; }

    void displayMarket() const {
        if (market.empty()) {
            cout << "  (prekiu nera)\n";
            return;
        }

        cout << "  " << left << setw(20) << "Preke"
            << right << setw(8) << "Pirkti"
            << setw(8) << "Pard."
            << setw(7) << "Kiekis"
            << "\n";

        printLine('-');

        int i = 1;

        for (const auto& entry : market) {
            const auto& m = entry.second;

            cout << "  " << i++ << ". "
                << left << setw(18) << entry.first
                << right << setw(7) << fixed << setprecision(1) << m.buyprice << "g"
                << setw(7) << fixed << setprecision(1) << m.sellprice << "g"
                << setw(6) << m.quantity;

            if (entry.second.isLegal == false) {
                setColor(4);
                cout << "    [Nelegalu]";
                setColor(7);
            }

            cout << "\n";
        }
    }

    void RemoveFromMarket(const string& itemName, int quantity) {
        if (market.find(itemName) == market.end())
            throw runtime_error("Preke turguje nerasta!");

        if (quantity <= 0)
            throw runtime_error("Netinkamas kiekis!");

        if (quantity > market[itemName].quantity)
            throw runtime_error("Turguje nera tiek prekiu!");

        market[itemName].buyprice *= 1.0 + (0.05 * quantity);
        market[itemName].quantity -= quantity;
    }

    void AddToMarket(Item item, const string& itemName, int quantity) {
        if (quantity <= 0)
            throw runtime_error("Netinkamas kiekis!");

        marketListing& m = market[itemName];

        m.item = item;

        // If buyprice is 0, buy only.
        if (m.buyprice > 0.0 && m.maxquantity > 0) {
            m.quantity += quantity;

            if (m.quantity > m.maxquantity) {
                m.quantity = m.maxquantity;
            }

            m.buyprice *= 0.95;
        }

        // More supply / lower demand town pays less.
        m.sellprice *= 0.95;
    }

    void restockMarket() {
        for (auto& entry : market) {
            marketListing& m = entry.second;

            // Do not restock towns that only buy this item and illegal items
            if (m.buyprice <= 0.0 || m.maxquantity <= 0 || m.isLegal == false)
                continue;

            int missingStock = m.maxquantity - m.quantity;

            if (missingStock <= 0)
                continue;

            int restockAmount = rand() % 3; // 0 to 2 items per day

            if (restockAmount == 0)
                continue;

            if (restockAmount > missingStock)
                restockAmount = missingStock;

            m.quantity += restockAmount;
        }
    }
};

class Player {
    double gold;
    int invlimit = 30; // weight limit for inventory
public:
    map<string, inventoryListing> inventory;
    set<string> visitedTowns;

    Player(double startingGold) : gold(startingGold) {}

    double getGold() const { return gold; }

    int getTotalWeight() const {
        int total = 0;

        for (const auto& i : inventory) {
            total += i.second.quantity * i.second.item.getWeight();
        }

        return total;
    }

    void buy(Item item, double totalPrice, int quantity, double unitPrice, bool legal) {
        if (quantity <= 0)
            throw runtime_error("Netinkamas kiekis!");

        if (totalPrice > gold)
            throw runtime_error("Nepakanka aukso!");

        string n = item.getName();

        if (getTotalWeight() + (item.getWeight() * quantity) > invlimit) {
            throw runtime_error("Tiek panesti negalite! (riba: 30)");
        }

        gold -= totalPrice;
        inventory[n].item = item;
        inventory[n].quantity += quantity;
        inventory[n].boughtAt = unitPrice;
        inventory[n].isLegal = legal;
    }

    void sell(Item item, double totalProfit, int quantity) {
        string n = item.getName();

        if (quantity <= 0)
            throw runtime_error("Netinkamas kiekis!");

        if (inventory.find(n) == inventory.end() || quantity > inventory[n].quantity)
            throw runtime_error("Neturite tiek sios prekes!");

        gold += totalProfit;
        inventory[n].quantity -= quantity;

        if (inventory[n].quantity == 0) {
            inventory.erase(n);
        }
    }

    void spendGold(double amount) {
        if (amount > gold) {
            gold = 0;
            throw runtime_error("Jums baigesi auksas!");
        }

        gold -= amount;
    }

    bool isInventoryEmpty() const { return inventory.empty(); }

    void displayInventory() const {
        if (inventory.empty()) {
            cout << "  (tuscia)\n";
            return;
        }

        cout << "  " << left
            << setw(6) << "Nr."
            << setw(20) << "Preke"
            << setw(8) << "Kiekis"
            << setw(12) << "Pirkta uz"
            << endl;

        printLine('-');

        int number = 1;

        for (const auto& i : inventory) {
            cout << "  "
                << left << setw(6) << (to_string(number++) + ".")
                << setw(20) << i.first
                << setw(8) << i.second.quantity
                << i.second.boughtAt << "g";

            if (i.second.daysleft > 0) {
                cout << "  [suges po " << i.second.daysleft << " d.]";
            }

            if (i.second.isLegal == false) {
                setColor(4);
                cout << "  [Nelegalu!]";
                setColor(7);
            }

            cout << endl;
        }
    }

    void checkSpoilage() {
        vector<string> spoiled;

        for (auto& i : inventory) {
            if (i.second.daysleft > 0) {
                i.second.daysleft--;

                if (i.second.daysleft == 0) {
                    spoiled.push_back(i.first);
                }
            }
        }

        for (const auto& name : spoiled) {
            inventory.erase(name);
            cout << "  [!] Jusu preke \"" << name << "\" sugedo ir buvo ismesta!\n";
        }
    }
};

class Trader : public Player {
    string name;

public:
    Trader(string traderName, double startingGold)
        : Player(startingGold), name(traderName) {
    }

    void makeMove() {
        cout << "\n  [AI] " << name << " apziuri turgu ir iesko pelno.\n";
    }
};

class daycounter {
    int day;
    int maxdays;
public:
    daycounter(int max) : day(1), maxdays(max) {}

    daycounter& operator++() {
        day++;
        return *this;
    }

    void addDays(int amount) {
        day += amount;
    }

    bool isOver() const { return day > maxdays; }
    int getDay() const { return day; }
    int getMax() const { return maxdays; }
};

// -- status bar ---------------------------------------------
void printStatusBar(int day, double gold, const string& town) {
    printLine('=');

    cout << " Diena " << setw(2) << day << " / 30"
        << "   |   ";
        setColor(6);
        cout << "Auksas: " << fixed << setprecision(1) << setw(8) << gold << "g";
        setColor(7);
        cout << "   |   " << town
        << endl;

    printLine('=');
}

void runEvent(Player& player, Town& starting_town, Town& third_town, Town& kaunas_town, Town& pabrade_town, bool choice4, daycounter& day) {
    int event = rand() % 15;

    if (event == 0) {
        if (player.inventory.find("Saunamasis ginklas") == player.inventory.end()) {
            setColor(4);
            cout << "  [!] BANDITU UZPUOLIMAS! Praradote 25g.\n";
            setColor(7);
            try {
                player.spendGold(25);
            }
            catch (...) {}

            if (choice4) {
                pausePrompt();
            }
        }
        else {
            setColor(4);
            cout << "  [!] BANDITAI UZPUOLE, bet jusu saunamasis ginklas juos isgasdino!\n";
            setColor(7);
            if (choice4) {
                pausePrompt();
            }
        }
    }
    else if (event == 1) {
        setColor(4);
        cout << "  [!] SAUSRA! Grudu kainos pakilo.\n";
        setColor(7);
        if (starting_town.market.count("Grudai")) {
            starting_town.market["Grudai"].buyprice *= 1.5;
        }

        if (third_town.market.count("Grudai")) {
            third_town.market["Grudai"].buyprice *= 1.5;
        }

        if (choice4) {
            pausePrompt();
        }
    }
    else if (event == 3) {
        setColor(4);
        cout << "  [!] Pabradeje pasirode itartini pardavejai!\n";
        setColor(7);
        pabrade_town.AddToMarket(pabrade_town.market["Kontrabanda"].item, "Kontrabanda", 1);

        if (choice4) {
            pausePrompt();
        }
    }
    else if (event == 4 && choice4 == false) {
        if (player.inventory.count("Kontrabanda")) {
            setColor(4);
            cout << "  [!] ATSITIKTINE POLICIJOS PATIKRA! Rasta kontrabanda!\n";
            cout << "  Jums skirta 300g bauda ir 5 dienos kalejimo!\n";
            setColor(7);
            try {
                player.spendGold(300);
            }
            catch (runtime_error& e) {
                cout << "  [!] " << e.what() << "\n";
            }

            player.inventory.erase("Kontrabanda");
            day.addDays(5);
        }

        if (choice4) {
            pausePrompt();
        }
    }
    else if (event == 5 && choice4 == false) {
        if (player.inventory.count("Kontrabanda")) {
            setColor(4);
            cout << "  [!] ATSITIKTINE POLICIJOS PATIKRA! Rasta kontrabanda!\n";
            cout << "  Jums skirta 300g bauda ir 5 dienos kalejimo!\n";
            setColor(7);
            try {
                player.spendGold(300);
            }
            catch (runtime_error& e) {
                cout << "  [!] " << e.what() << "\n";
            }

            player.inventory.erase("Kontrabanda");
            day.addDays(5);
        }

        if (choice4) {
            pausePrompt();
        }
    }
    else if (event == 6 && choice4 == false) {
        if (player.inventory.count("Kontrabanda")) {
            setColor(4);
            cout << "  [!] ATSITIKTINE POLICIJOS PATIKRA! Rasta kontrabanda!\n";
            cout << "  Jums skirta 300g bauda ir 5 dienos kalejimo!\n";
            setColor(7);
            try {
                player.spendGold(300);
            }
            catch (runtime_error& e) {
                cout << "  [!] " << e.what() << "\n";
            }

            player.inventory.erase("Kontrabanda");
            day.addDays(5);
        }

        if (choice4) {
            pausePrompt();
        }
    }
}

int readInt(const string& prompt) {
    int value;

    while (true) {
        cout << prompt;

        if (cin >> value) {
            return value;
        }

        cin.clear();
        cin.ignore(10000, '\n');

        cout << "  [!] Iveskite tinkama skaiciu.\n";
    }
}

template <typename T>
T addValues(T a, T b) {
    return a + b;
}

// -- main ----------------------------------------------------
int main() {
    srand(time(0));

    // -- items (name, basePrice, weight) -----------------------------------------
    // weight guide: 1=tiny, 2=small, 3=medium, 4=heavy, 5=very heavy

    Item bread("Duona", 10.0, 1, true),
        grain("Grudai", 15.0, 3, true),
        wool("Vilna", 25.0, 3, true),
        fish("Zuvis", 20.0, 2, true),
        salt("Druska", 30.0, 2, true),
        timber("Mediena", 40.0, 5, true),
        ironOre("Gelezies ruda", 60.0, 4, true),
        leather("Oda", 45.0, 2, true),
        medicine("Vaistai", 120.0, 1, true),
        potion("Gydomasis eliksyras", 100.0, 1, true),
        sword("Kardas", 250.0, 3, true),
        axe("Kirvis", 300.0, 4, true),
        sourCream("Grietine", 18.0, 2, true),
        firearm("Saunamasis ginklas", 400.0, 3, true),
        spices("Prieskoniai", 150.0, 1, true),
        rope("Virve", 20.0, 2, true),
        candles("Zvakes", 15.0, 1, true),
        coal("Anglis", 25.0, 4, true),
        contraband("Kontrabanda", 300, 3, false);

    // -- towns -------------------------------------------------------------------

    Town starting_town("Vilnius");
    Town second_town("Siauliai");
    Town third_town("Kaunas");
    Town port_town("Klaipeda");
    Town dairy_town("Vilkaviskis");
    Town border_town("Pabrade");

    // -- markets -----------------------------------------------------------------

    starting_town.market = {
        {"Duona",               {bread,       5.0,   4.0,   8, 10, true}},
        {"Grudai",              {grain,       8.0,   7.0,  10, 12, true}},
        {"Vilna",               {wool,       13.0,  11.0,   5,  7, true}},
        {"Zvakes",              {candles,     9.0,   7.0,   6,  8, true}},
        {"Mediena",             {timber,     28.0,  22.0,   4,  6, true}},
        // buy only
        {"Kirvis",              {axe,          0.0,  220.0,  0,  0, true}},
        {"Vaistai",             {medicine,     0.0,   90.0,  0,  0, true}},
        {"Kontrabanda",         {contraband,   0.0,  280.0,  0,  5, false}},
    };

    // SIAULIAI
    second_town.market = {
        {"Zuvis",               {fish,       14.0,  12.0,   8, 10, true}},
        {"Druska",              {salt,       18.0,  15.0,   6,  8, true}},
        {"Oda",                 {leather,    38.0,  32.0,   4,  6, true}},
        {"Kardas",              {sword,     180.0, 160.0,   2,  3, true}},
        {"Virve",               {rope,       16.0,  14.0,   5,  7, true}},
        {"Zvakes",              {candles,    14.0,  12.0,   5,  7, true}},
        // good buyers
        {"Grietine",            {sourCream,   0.0,   22.0,  0,  0, true}},
        {"Vilna",               {wool,        0.0,   20.0,  0,  0, true}},
        {"Prieskoniai",         {spices,      0.0,  190.0,  0,  0, true}},
    };

    third_town.market = {
        {"Gelezies ruda",       {ironOre,    42.0,  36.0,   6,  8, true}},
        {"Anglis",              {coal,       18.0,  14.0,   8, 10, true}},
        {"Vaistai",             {medicine,   95.0,  78.0,   3,  5, true}},
        {"Kirvis",              {axe,       230.0, 200.0,   2,  3, true}},
        {"Mediena",             {timber,     38.0,  34.0,   5,  7, true}},
        {"Oda",                 {leather,    55.0,  48.0,   3,  5, true}},  
        // buys only
        {"Grudai",              {grain,       0.0,   18.0,  0,  0, true}},
        {"Saunamasis ginklas",  {firearm,     0.0,  460.0,  0,  0, true}},
    };

    port_town.market = {
        {"Zuvis",               {fish,        5.0,   4.0,  12, 16, true}},
        {"Prieskoniai",         {spices,    100.0,  85.0,   3,  5, true}},
        {"Druska",              {salt,       12.0,  10.0,   8, 10, true}},
        {"Virve",               {rope,        8.0,   6.0,   8, 10, true}},
        {"Anglis",              {coal,       20.0,  16.0,   5,  7, true}},
        {"Saunamasis ginklas",  {firearm,   300.0, 260.0,   2,  3, true}},  
        // buys only
        {"Vilna",               {wool,        0.0,   32.0,  0,  0, true}},
        {"Mediena",             {timber,      0.0,   48.0,  0,  0, true}},  
        {"Grudai",              {grain,       0.0,   22.0,  0,  0, true}},
    };

    dairy_town.market = {
        {"Grietine",            {sourCream,   5.0,   4.0,  10, 14, true}},
        {"Duona",               {bread,       4.0,   3.0,   8, 10, true}},
        {"Grudai",              {grain,       7.0,   6.0,   8, 10, true}},
        {"Zvakes",              {candles,     7.0,   6.0,   6,  8, true}},
        {"Vilna",               {wool,       11.0,  10.0,   6,  8, true}},
        // buys only
        {"Vaistai",             {medicine,    0.0,   95.0,  0,  0, true}},
        {"Kirvis",              {axe,         0.0,  240.0,  0,  0, true}},
    };

    border_town.market = {
        {"Saunamasis ginklas",  {firearm,   310.0, 250.0,   2,  4, true}},
        {"Gelezies ruda",       {ironOre,    35.0,  28.0,   5,  7, true}},
        {"Anglis",              {coal,       13.0,  11.0,   6,  8, true}},
        {"Vaistai",             {medicine,   75.0,  60.0,   2,  4, true}},
        {"Oda",                 {leather,    30.0,  25.0,   4,  6, true}},
        {"Kontrabanda",         {contraband, 45.0,   0.0,   0,  5, false}},
    };

    // -- connections --------------------------------------------------------------

    starting_town.connections = { {"Siauliai", 10}, {"Vilkaviskis", 5}, {"Kaunas", 15} };
    second_town.connections = { {"Vilnius", 10}, {"Kaunas", 15}, {"Klaipeda", 20} };
    third_town.connections = { {"Vilnius", 20}, {"Siauliai", 15}, {"Pabrade", 15} };
    port_town.connections = { {"Siauliai", 15}, {"Pabrade", 20} };
    dairy_town.connections = { {"Vilnius", 5}, {"Pabrade", 10} };
    border_town.connections = { {"Kaunas", 15}, {"Klaipeda", 20}, {"Vilkaviskis", 10} };

    Player player(200.0);
	Trader aiTrader("Jonas", 200.0);
    Town* currentTown = &starting_town;
    daycounter day(30);

    // title screen
    clearScreen();
    printHeader("  PIRKLIO ZAIDIMAS  ");

    cout << "\n  Surinkite ";
    setColor(6);
    cout << "1500g ";
    setColor(7);
    cout << "iki 30 dienos, kad laimetumete!\n";
    cout << "  Pradinis auksas: ";
    setColor(6);
    cout << "200g\n\n";
    setColor(7);
    cout << "\nSpauskite Enter, kad testumete...";

    cin.get();

    while (!day.isOver()) {
        clearScreen();

        printStatusBar(day.getDay(), player.getGold(), currentTown->retrieveTown());

        // inventory
        cout << "\n INVENTORIUS\n";
        cout << "  Krovinys: " << player.getTotalWeight() << " / 30\n";
        player.displayInventory();

        // market
        cout << "\n " << currentTown->retrieveTown() << " TURGUS\n";
        currentTown->displayMarket();

        // menu
        printLine();

        cout << " 1. Pirkti    2. Parduoti    3. Keliauti    4. Baigti diena    5. Iseiti\n";

        printLine();

        int choice = readInt(" > ");

        if (choice == 1) {
            clearScreen();

            printHeader("PIRKTI PREKES");

            currentTown->displayMarket();

            // build numbered list from market
            vector<pair<string, marketListing>> items(
                currentTown->market.begin(),
                currentTown->market.end());

            int pick = readInt("\n  Pasirinkite prekes numeri (0 - atsaukti): ");

            if (pick < 1 || pick >(int)items.size()) {
                pausePrompt();
            }
            else {
                string itemname = items[pick - 1].first;

                int qty = readInt("  Kiekis: ");

                try {
                    if (currentTown->market[itemname].buyprice == 0.0)
                        throw runtime_error("Sis miestas sios prekes neparduoda!");

                    double unit = currentTown->market[itemname].buyprice;
                    double total = unit * qty;

                    if (qty > currentTown->market[itemname].quantity)
                        throw runtime_error("Turguje nera tiek prekiu!");

                    player.buy(currentTown->market[itemname].item, total, qty, unit, currentTown->market[itemname].isLegal);
                    currentTown->RemoveFromMarket(itemname, qty);

                    cout << "\n  Nupirkta: " << qty << "x " << itemname
                        << " uz " << total << "g\n"
                        << "  Likes auksas: " << player.getGold() << "g\n";

                    if (itemname == "Zuvis" || itemname == "Duona" || itemname == "Grietine") {
                        player.inventory[itemname].daysleft = 3;
                    }
                }
                catch (runtime_error& e) {
                    cout << "\n  [!] " << e.what() << "\n";
                }

                pausePrompt();
            }
        }
        else if (choice == 2) {
            clearScreen();

            printHeader("PARDUOTI PREKES");

            player.displayInventory();

            vector<pair<string, inventoryListing>> invItems(
                player.inventory.begin(),
                player.inventory.end());

            if (invItems.empty()) {
                pausePrompt();
            }
            else {
                int pick = readInt("\n  Pasirinkite prekes numeri (0 - atsaukti): ");

                if (pick == 0) {
                    pausePrompt();
                }
                else if (pick < 1 || pick >(int)invItems.size()) {
                    cout << "\n  [!] Netinkamas prekes numeris.\n";
                    pausePrompt();
                }
                else {
                    string itemname = invItems[pick - 1].first;

                    int quantity = readInt("Kiekis:  ");

                    try {
                        double unitPrice = currentTown->market.count(itemname)
                            ? currentTown->market[itemname].sellprice
                            : 0.0;

                        if (unitPrice == 0.0)
                            throw runtime_error("Sis miestas sios prekes neperka!");

                        double totalProfit = unitPrice * quantity;

                        player.sell(currentTown->market[itemname].item, totalProfit, quantity);

                        if (currentTown->market[itemname].isLegal == true) {
                            currentTown->AddToMarket(currentTown->market[itemname].item, itemname, quantity);
                        }

                        cout << "\n  Parduota: " << quantity << "x " << itemname
                            << " uz " << totalProfit << "g\n"
                            << "  Dabar turite aukso: " << player.getGold() << "g\n";
                    }
                    catch (runtime_error& e) {
                        cout << "\n  [!] " << e.what() << "\n";
                    }

                    pausePrompt();
                }
            }
        }
        else if (choice == 3) {
            clearScreen();

            printHeader("KELIONE");

            cout << "\n  Is miesto " << currentTown->retrieveTown() << " galite keliauti i:\n\n";

            int i = 1;

            vector<pair<string, int>> opts(
                currentTown->connections.begin(),
                currentTown->connections.end());

            for (auto& c : opts) {
                cout << "  " << i++ << ". " << c.first << "  (" << c.second << "g mokestis)\n";
            }

            int tc = readInt("\n  0. Atsaukti\n  > ");

            if (tc >= 1 && tc <= (int)opts.size()) {
                string dest = opts[tc - 1].first;
                int toll = opts[tc - 1].second;

                Town* previous = currentTown;

                if (dest == "Vilnius") {
                    currentTown = &starting_town;
                }
                else if (dest == "Siauliai") {
                    currentTown = &second_town;
                }
                else if (dest == "Kaunas") {
                    currentTown = &third_town;
                }
                else if (dest == "Klaipeda") {
                    currentTown = &port_town;
                }
                else if (dest == "Vilkaviskis") {
                    currentTown = &dairy_town;
                }
                else if (dest == "Pabrade") {
                    currentTown = &border_town;
                }

                try {
                    player.spendGold(toll);

                    player.visitedTowns.insert(dest);

                    cout << "\n  Nukeliavote i " << dest << ".\n";
                    cout << "  Sumoketas mokestis: " << toll << "g  |  Likes auksas: " << player.getGold() << "g\n";

                    ++day;
                    aiTrader.makeMove();
                    player.checkSpoilage();

                    starting_town.restockMarket();
                    second_town.restockMarket();
                    third_town.restockMarket();
                    port_town.restockMarket();
                    dairy_town.restockMarket();
                    border_town.restockMarket();

                    runEvent(player, starting_town, third_town, third_town, border_town, false, day);
                }
                catch (runtime_error& e) {
                    currentTown = previous;

                    cout << "\n  [!] " << e.what() << "\n";
                }
            }

            pausePrompt();
        }
        else if (choice == 4) {
            ++day;

            cout << "\n  Diena baigta.\n";

            aiTrader.makeMove();
            player.checkSpoilage();

            starting_town.restockMarket();
            second_town.restockMarket();
            third_town.restockMarket();
            port_town.restockMarket();
            dairy_town.restockMarket();
            border_town.restockMarket();

            runEvent(player, starting_town, third_town, third_town, border_town, true, day);
        }
        else if (choice == 5) {
            break;
        }

        // win / lose check
        if (day.isOver()) {
            clearScreen();

            printLine('*');

            if (player.getGold() >= 1500.0) {
                cout << "  JUS LAIMEJOTE! Galutinis auksas: " << player.getGold() << "g\n";
            }
            else {
                cout << "  JUS PRALAIMEJOTE! ZAIDIMAS BAIGTAS. Galutinis auksas: " << player.getGold()
                    << "g  (reikejo 1500g)\n";
            }

            printLine('*');

            break;
        }
    }
    pausePrompt();
    return 0;
}