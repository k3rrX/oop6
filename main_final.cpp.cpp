#include <iostream>
#include <vector>
#include <memory>
#include <fstream>
#include <string>
#include <cmath>
#include <algorithm>
#include <random>

// ==================== Observer Pattern ====================
class Observer {
public:
    virtual void update(const std::string& event) = 0;
    virtual ~Observer() = default;
};

class LogObserver : public Observer {
    std::ofstream logFile;
public:
    LogObserver() {
        logFile.open("log.txt", std::ios::app);
        if (!logFile) {
            std::cerr << "Cannot open log.txt\n";
        }
    }
    ~LogObserver() {
        if (logFile.is_open()) logFile.close();
    }
    void update(const std::string& event) override {
        if (logFile.is_open()) {
            logFile << event << std::endl;
        }
    }
};

class ConsoleObserver : public Observer {
public:
    void update(const std::string& event) override {
        std::cout << "[EVENT] " << event << std::endl;
    }
};

class Subject {
    std::vector<Observer*> observers;
public:
    void attach(Observer* obs) {
        observers.push_back(obs);
    }
    void notify(const std::string& event) {
        for (auto obs : observers) {
            obs->update(event);
        }
    }
};

// ==================== NPC Base Class ====================
class NPC {
protected:
    std::string name;
    int x, y;
    int health;
    int damage;
    int attackRange;

public:
    NPC(const std::string& n, int x, int y, int h, int d, int r)
        : name(n), x(x), y(y), health(h), damage(d), attackRange(r) {
    }

    virtual ~NPC() = default;

    virtual std::string getType() const = 0;
    virtual void accept(class Visitor& v) = 0;

    std::string getName() const { return name; }
    int getX() const { return x; }
    int getY() const { return y; }
    int getHealth() const { return health; }
    int getDamage() const { return damage; }
    int getAttackRange() const { return attackRange; }

    void takeDamage(int dmg) {
        health -= dmg;
        if (health < 0) health = 0;
    }

    bool isAlive() const { return health > 0; }

    double distanceTo(const NPC& other) const {
        return sqrt(pow(x - other.x, 2) + pow(y - other.y, 2));
    }

    virtual void print() const {
        std::cout << getType() << " '" << name << "' at ("
            << x << "," << y << ") HP: " << health
            << " DMG: " << damage << " RNG: " << attackRange;
    }
};

// ==================== Concrete NPC Types ====================
class Warrior : public NPC {
public:
    Warrior(const std::string& n, int x, int y)
        : NPC(n, x, y, 100, 30, 50) {
    }

    std::string getType() const override { return "Warrior"; }
    void accept(Visitor& v) override;
};

class Mage : public NPC {
public:
    Mage(const std::string& n, int x, int y)
        : NPC(n, x, y, 60, 50, 100) {
    }

    std::string getType() const override { return "Mage"; }
    void accept(Visitor& v) override;
};

class Archer : public NPC {
public:
    Archer(const std::string& n, int x, int y)
        : NPC(n, x, y, 70, 40, 150) {
    }

    std::string getType() const override { return "Archer"; }
    void accept(Visitor& v) override;
};

class Dragon : public NPC {
public:
    Dragon(const std::string& n, int x, int y)
        : NPC(n, x, y, 200, 60, 80) {
    }

    std::string getType() const override { return "Dragon"; }
    void accept(Visitor& v) override;
};

// ==================== Visitor Pattern ====================
class Visitor {
public:
    virtual void visit(Warrior& w) = 0;
    virtual void visit(Mage& m) = 0;
    virtual void visit(Archer& a) = 0;
    virtual void visit(Dragon& d) = 0;
    virtual ~Visitor() = default;
};

// Forward declaration implementations
void Warrior::accept(Visitor& v) { v.visit(*this); }
void Mage::accept(Visitor& v) { v.visit(*this); }
void Archer::accept(Visitor& v) { v.visit(*this); }
void Dragon::accept(Visitor& v) { v.visit(*this); }

class BattleVisitor : public Visitor {
    NPC* attacker;
    int battleRange;
    Subject& logger;
    bool targetKilled;

public:
    BattleVisitor(NPC* att, int range, Subject& log)
        : attacker(att), battleRange(range), logger(log), targetKilled(false) {
    }

    void performAttack(NPC& target) {
        if (!attacker->isAlive() || !target.isAlive()) return;

        double dist = attacker->distanceTo(target);
        if (dist > battleRange) return;

        // Battle logic
        target.takeDamage(attacker->getDamage());
        if (!target.isAlive()) {
            std::string event = attacker->getName() + " (" + attacker->getType() +
                ") killed " + target.getName() + " (" + target.getType() + ")";
            logger.notify(event);
            targetKilled = true;
        }
    }

    void visit(Warrior& w) override { performAttack(w); }
    void visit(Mage& m) override { performAttack(m); }
    void visit(Archer& a) override { performAttack(a); }
    void visit(Dragon& d) override { performAttack(d); }

    bool wasTargetKilled() const { return targetKilled; }
};

// ==================== Factory Pattern ====================
class NPCFactory {
public:
    static std::unique_ptr<NPC> createNPC(const std::string& type,
        const std::string& name,
        int x, int y) {
        if (type == "Warrior") return std::make_unique<Warrior>(name, x, y);
        if (type == "Mage") return std::make_unique<Mage>(name, x, y);
        if (type == "Archer") return std::make_unique<Archer>(name, x, y);
        if (type == "Dragon") return std::make_unique<Dragon>(name, x, y);
        return nullptr;
    }

    static std::unique_ptr<NPC> loadFromString(const std::string& data) {
        std::string type, name;
        int x, y;
        size_t pos1 = data.find(',');
        size_t pos2 = data.find(',', pos1 + 1);
        size_t pos3 = data.find(',', pos2 + 1);

        if (pos1 == std::string::npos || pos2 == std::string::npos || pos3 == std::string::npos) {
            return nullptr;
        }

        type = data.substr(0, pos1);
        name = data.substr(pos1 + 1, pos2 - pos1 - 1);
        x = std::stoi(data.substr(pos2 + 1, pos3 - pos2 - 1));
        y = std::stoi(data.substr(pos3 + 1));

        return createNPC(type, name, x, y);
    }
};

// ==================== Dungeon Editor ====================
class DungeonEditor {
    std::vector<std::unique_ptr<NPC>> npcs;
    Subject logger;
    LogObserver fileObserver;
    ConsoleObserver consoleObserver;

public:
    DungeonEditor() {
        logger.attach(&fileObserver);
        logger.attach(&consoleObserver);
    }

    void addNPC(std::unique_ptr<NPC> npc) {
        if (npc) {
            npcs.push_back(std::move(npc));
        }
    }

    void createNPC() {
        std::string type, name;
        int x, y;

        std::cout << "Enter NPC type (Warrior/Mage/Archer/Dragon): ";
        std::cin >> type;
        std::cout << "Enter NPC name: ";
        std::cin >> name;
        std::cout << "Enter X coordinate (0-500): ";
        std::cin >> x;
        std::cout << "Enter Y coordinate (0-500): ";
        std::cin >> y;

        if (x <= 0 || x > 500 || y <= 0 || y > 500) {
            std::cout << "Invalid coordinates! Must be 0 < x,y <= 500\n";
            return;
        }

        auto npc = NPCFactory::createNPC(type, name, x, y);
        if (npc) {
            addNPC(std::move(npc));
            std::cout << "NPC created successfully!\n";
        }
        else {
            std::cout << "Invalid NPC type!\n";
        }
    }

    void printAll() const {
        if (npcs.empty()) {
            std::cout << "No NPCs in dungeon.\n";
            return;
        }

        std::cout << "\n=== NPC List ===\n";
        for (size_t i = 0; i < npcs.size(); ++i) {
            std::cout << i + 1 << ". ";
            npcs[i]->print();
            std::cout << std::endl;
        }
    }

    void saveToFile(const std::string& filename) {
        std::ofstream file(filename);
        if (!file) {
            std::cout << "Cannot open file for writing!\n";
            return;
        }

        for (const auto& npc : npcs) {
            file << npc->getType() << ","
                << npc->getName() << ","
                << npc->getX() << ","
                << npc->getY() << "\n";
        }

        file.close();
        std::cout << "Saved " << npcs.size() << " NPCs to " << filename << std::endl;
    }

    void loadFromFile(const std::string& filename) {
        std::ifstream file(filename);
        if (!file) {
            std::cout << "Cannot open file for reading!\n";
            return;
        }

        npcs.clear();
        std::string line;
        int count = 0;

        while (std::getline(file, line)) {
            auto npc = NPCFactory::loadFromString(line);
            if (npc) {
                npcs.push_back(std::move(npc));
                count++;
            }
        }

        file.close();
        std::cout << "Loaded " << count << " NPCs from " << filename << std::endl;
    }

    void startBattle(int range) {
        std::cout << "\n=== BATTLE START (Range: " << range << ") ===\n";

        // Random shuffle for battle order
        std::random_device rd;
        std::mt19937 g(rd());
        std::shuffle(npcs.begin(), npcs.end(), g);

        bool battleOccurred = false;

        for (size_t i = 0; i < npcs.size(); ++i) {
            if (!npcs[i]->isAlive()) continue;

            for (size_t j = 0; j < npcs.size(); ++j) {
                if (i == j) continue;
                if (!npcs[j]->isAlive()) continue;

                BattleVisitor visitor(npcs[i].get(), range, logger);
                npcs[j]->accept(visitor);

                if (visitor.wasTargetKilled()) {
                    battleOccurred = true;
                }
            }
        }

        // Remove dead NPCs
        npcs.erase(std::remove_if(npcs.begin(), npcs.end(),
            [](const std::unique_ptr<NPC>& npc) { return !npc->isAlive(); }),
            npcs.end());

        if (!battleOccurred) {
            std::cout << "No battles occurred (NPCs out of range)\n";
        }
        else {
            std::cout << "Battle finished! Remaining NPCs: " << npcs.size() << std::endl;
        }
    }

    void showMenu() {
        while (true) {
            std::cout << "\n=== Balagur Fate 3 Dungeon Editor ===\n";
            std::cout << "1. Add NPC\n";
            std::cout << "2. Show all NPCs\n";
            std::cout << "3. Save to file\n";
            std::cout << "4. Load from file\n";
            std::cout << "5. Start battle\n";
            std::cout << "6. Exit\n";
            std::cout << "Choice: ";

            int choice;
            std::cin >> choice;

            switch (choice) {
            case 1: createNPC(); break;
            case 2: printAll(); break;
            case 3: saveToFile("dungeon.txt"); break;
            case 4: loadFromFile("dungeon.txt"); break;
            case 5: {
                int range;
                std::cout << "Enter battle range: ";
                std::cin >> range;
                startBattle(range);
                break;
            }
            case 6: return;
            default: std::cout << "Invalid choice!\n";
            }
        }
    }
};

// ==================== Main ====================
int main() {
    DungeonEditor editor;

    // Add some default NPCs for testing
    editor.addNPC(NPCFactory::createNPC("Warrior", "Conan", 100, 100));
    editor.addNPC(NPCFactory::createNPC("Mage", "Merlin", 150, 150));
    editor.addNPC(NPCFactory::createNPC("Archer", "Legolas", 200, 50));
    editor.addNPC(NPCFactory::createNPC("Dragon", "Smaug", 300, 300));

    std::cout << "Welcome to Balagur Fate 3 Dungeon Editor!\n";
    std::cout << "4 default NPCs added for testing.\n";

    editor.showMenu();

    return 0;
}