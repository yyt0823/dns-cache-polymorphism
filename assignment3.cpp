#include <iostream>
#include <fstream>
#include <string>
#include <stdexcept>   
#include <cctype>      
#include <sstream>     


static char firstLetter(const std::string &domain) {
    for (char c : domain) {
        if (std::isalpha(static_cast<unsigned char>(c))) {
            return static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        }
    }
    return 'A';
}

/*******************************************************
 * Base DNSManager 
 *******************************************************/
class DNSManager {
public:
    DNSManager() {}
    virtual ~DNSManager() {}
    virtual std::string getIPFromDNS(const std::string &domain) {
        std::ifstream file("dns.txt");
        if (!file.is_open()) {
            throw std::runtime_error("DNSManager::getIPFromDNS: cannot open dns.txt");
        }
        std::string line;
        while (std::getline(file, line)) {
            std::size_t pos = line.find('=');
            if (pos != std::string::npos) {
                std::string d = line.substr(0, pos);
                std::string ip = line.substr(pos + 1);
                if (d == domain) {
                    return ip;
                }
            }
        }
        throw std::runtime_error("DNSManager::getIPFromDNS: domain '" + domain + "' not found");
    }
    virtual bool updateIPInDNS(const std::string &domain, const std::string &ip) {
        std::ifstream fin("dns.txt");
        bool found = false;
        std::stringstream buffer;
        if (fin.is_open()) {
            std::string line;
            while (std::getline(fin, line)) {
                std::size_t pos = line.find('=');
                if (pos != std::string::npos) {
                    std::string d = line.substr(0, pos);
                    std::string oldIP = line.substr(pos + 1);
                    if (d == domain) {
                        buffer << domain << "=" << ip << "\n";
                        found = true;
                    } else {
                        buffer << d << "=" << oldIP << "\n";
                    }
                } else {
                    buffer << line << "\n";
                }
            }
            fin.close();
        }
        if (!found) {
            buffer << domain << "=" << ip << "\n";
        }

        std::ofstream fout("dns.txt", std::ios::trunc);
        if (!fout.is_open()) {
            throw std::runtime_error("DNSManager::updateIPInDNS: cannot open dns.txt for writing");
        }
        fout << buffer.str();
        fout.close();
        return true;
    }

    virtual void printDNSFile() {
        std::cout << "\n[DNSManager] dns.txt contents:\n";
        std::ifstream file("dns.txt");
        if (!file.is_open()) {
            std::cout << "  (dns.txt not found or cannot open)\n";
            return;
        }
        std::string line;
        while (std::getline(file, line)) {
            std::cout << "  " << line << "\n";
        }
        file.close();
    }

    virtual void addOrUpdateDNS(const std::string &domain, const std::string &ip) {
        updateIPInDNS(domain, ip);
    }
};

/*******************************************************
 * Q2 DistributedDNSManager inherits from DNSManager
 *******************************************************/
class DistributedDNSManager : public DNSManager {
public:
    DistributedDNSManager() {}
    virtual ~DistributedDNSManager() {}

    // Overridden getIPFromDNS
    std::string getIPFromDNS(const std::string &domain) override {
        std::string fname = pickFile(domain);
        std::ifstream fin(fname.c_str());
        if (!fin.is_open()) {
            throw std::runtime_error("DistributedDNSManager::getIPFromDNS: cannot open " + fname);
        }
        std::string line;
        while (std::getline(fin, line)) {
            std::size_t pos = line.find('=');
            if (pos != std::string::npos) {
                std::string d = line.substr(0, pos);
                std::string ip = line.substr(pos + 1);
                if (d == domain) {
                    return ip;
                }
            }
        }
        throw std::runtime_error("DistributedDNSManager::getIPFromDNS: domain '" + domain +
                                 "' not found in " + fname);
    }

    // Overridden updateIPInDNS
    bool updateIPInDNS(const std::string &domain, const std::string &ip) override {
        std::string fname = pickFile(domain);
        std::ifstream fin(fname.c_str());
        bool found = false;
        std::stringstream buffer;
        if (fin.is_open()) {
            std::string line;
            while (std::getline(fin, line)) {
                std::size_t pos = line.find('=');
                if (pos != std::string::npos) {
                    std::string d = line.substr(0, pos);
                    std::string oldIP = line.substr(pos + 1);
                    if (d == domain) {
                        buffer << domain << "=" << ip << "\n";
                        found = true;
                    } else {
                        buffer << d << "=" << oldIP << "\n";
                    }
                } else {
                    buffer << line << "\n";
                }
            }
            fin.close();
        }
        // if not found, append
        if (!found) {
            buffer << domain << "=" << ip << "\n";
        }

        std::ofstream fout(fname.c_str(), std::ios::trunc);
        if (!fout.is_open()) {
            throw std::runtime_error("DistributedDNSManager::updateIPInDNS: cannot open " + fname + " for writing");
        }
        fout << buffer.str();
        fout.close();
        return true;
    }

    // Overridden printDNSFile
    void printDNSFile() override {
        std::cout << "\n[DistributedDNSManager] printing dns1.txt, dns2.txt, dns3.txt\n";
        printOne("dns1.txt");
        printOne("dns2.txt");
        printOne("dns3.txt");
    }

    // Overridden addOrUpdateDNS
    void addOrUpdateDNS(const std::string &domain, const std::string &ip) override {
        updateIPInDNS(domain, ip);
    }

protected:
    // pickFile for the domain's first letter
    std::string pickFile(const std::string &domain) {
        char c = firstLetter(domain);
        if (c >= 'A' && c <= 'I') return "dns1.txt";
        if (c >= 'J' && c <= 'R') return "dns2.txt";
        return "dns3.txt";
    }

    void printOne(const std::string &fname) {
        std::cout << "  " << fname << ":\n";
        std::ifstream f(fname.c_str());
        if (!f.is_open()) {
            std::cout << "    (cannot open)\n";
            return;
        }
        std::string line;
        while (std::getline(f, line)) {
            std::cout << "    " << line << "\n";
        }
    }
};

/*******************************************************
 * Q4 EnhancedDistributedDNSManager inherits from DistributedDNSManager
 *******************************************************/
class EnhancedDistributedDNSManager : public DistributedDNSManager {
public:
    EnhancedDistributedDNSManager() {}
    virtual ~EnhancedDistributedDNSManager() {}

    //override getIPFromDNS to search if not in "expected" file
    std::string getIPFromDNS(const std::string &domain) override {
        try {
            return DistributedDNSManager::getIPFromDNS(domain);
        } catch (...) {
            for (auto &fname : {"dns1.txt", "dns2.txt", "dns3.txt"}) {
                std::ifstream fin(fname);
                if (fin.is_open()) {
                    std::string line;
                    while (std::getline(fin, line)) {
                        std::size_t pos = line.find('=');
                        if (pos != std::string::npos) {
                            std::string d = line.substr(0, pos);
                            std::string ip = line.substr(pos + 1);
                            if (d == domain) {
                                return ip;
                            }
                        }
                    }
                }
            }
            throw std::runtime_error("EnhancedDistributedDNSManager::getIPFromDNS: domain '" + domain + "' not in any file");
        }
    }

    // override updateIPInDNS
    bool updateIPInDNS(const std::string &domain, const std::string &ip) override {
        bool found = false;
        std::string foundFile;
        for (auto &fname : {"dns1.txt", "dns2.txt", "dns3.txt"}) {
            std::ifstream fin(fname);
            if (!fin.is_open()) continue;
            std::string line;
            while (std::getline(fin, line)) {
                std::size_t pos = line.find('=');
                if (pos != std::string::npos) {
                    std::string d = line.substr(0, pos);
                    if (d == domain) {
                        found = true;
                        foundFile = fname;
                        break;
                    }
                }
            }
            fin.close();
            if (found) break;
        }
        if (found) {
            return updateFileLine(foundFile, domain, ip);
        } else {
            std::string target = pickSmallestFile();
            std::cout << "[EnhancedDistributedDNSManager] Placing new domain '" 
                      << domain << "' into " << target << "\n";
            std::ofstream fout(target, std::ios::app);
            if (!fout.is_open()) {
                throw std::runtime_error("EnhancedDistributedDNSManager::updateIPInDNS: cannot open " + target);
            }
            fout << domain << "=" << ip << "\n";
            fout.close();
            return true;
        }
    }

    // override printDNSFile
    void printDNSFile() override {
        std::cout << "\n[EnhancedDistributedDNSManager] printing balanced dns1.txt, dns2.txt, dns3.txt\n";
        printOne("dns1.txt");
        printOne("dns2.txt");
        printOne("dns3.txt");
    }

private:
    bool updateFileLine(const std::string &fname, const std::string &domain, const std::string &ip) {
        std::ifstream fin(fname.c_str());
        if (!fin.is_open()) {
            throw std::runtime_error("EnhancedDistributedDNSManager::updateFileLine: cannot open " + fname);
        }
        std::stringstream buffer;
        bool found = false;
        std::string line;
        while (std::getline(fin, line)) {
            std::size_t pos = line.find('=');
            if (pos != std::string::npos) {
                std::string d = line.substr(0, pos);
                std::string oldIP = line.substr(pos + 1);
                if (d == domain) {
                    buffer << d << "=" << ip << "\n";
                    found = true;
                } else {
                    buffer << d << "=" << oldIP << "\n";
                }
            } else {
                buffer << line << "\n";
            }
        }
        fin.close();
        if (!found) {
            buffer << domain << "=" << ip << "\n";
        }
        std::ofstream fout(fname.c_str(), std::ios::trunc);
        if (!fout.is_open()) {
            throw std::runtime_error("EnhancedDistributedDNSManager::updateFileLine: cannot open " + fname);
        }
        fout << buffer.str();
        fout.close();
        return true;
    }

    std::string pickSmallestFile() {
        std::string files[3] = {"dns1.txt","dns2.txt","dns3.txt"};
        size_t smallestCount = (size_t)-1;
        std::string best = "dns1.txt";
        for (auto &f : files) {
            size_t c = lineCount(f);
            if (c < smallestCount) {
                smallestCount = c;
                best = f;
            }
        }
        return best;
    }

    size_t lineCount(const std::string &fname) {
        std::ifstream fin(fname.c_str());
        if (!fin.is_open()) return 0;
        size_t count = 0;
        std::string tmp;
        while (std::getline(fin, tmp)) {
            ++count;
        }
        return count;
    }
};

/*******************************************************
 * Base CacheManager
 *******************************************************/
class CacheManager {
protected:
    struct Node {
        std::string domain;
        std::string ip;
        int frequency;
        Node *prev;
        Node *next;
        Node(const std::string &d, const std::string &i)
            : domain(d), ip(i), frequency(1), prev(nullptr), next(nullptr) {}
    };

    Node *head;
    Node *tail;
    int capacity;
    int size;

    // We'll fetch from a DNSManager or derived object
    DNSManager *dns;

public:
    CacheManager(int cap, DNSManager *dnsPtr)
        : head(nullptr), tail(nullptr), capacity(cap), size(0), dns(dnsPtr) {}

    virtual ~CacheManager() {
        clearAll();
    }

    
    
    virtual std::string getIPAddress(const std::string &domain) {
        Node *n = findNode(domain);
        if (n) {
            n->frequency++;
            onHit(n); 
            return n->ip;
        } else {
            if (!dns) {
                throw std::runtime_error("CacheManager::getIPAddress: no DNS manager attached");
            }
            std::string ip = dns->getIPFromDNS(domain); 
            if (size == capacity) {
                evict();
            }
            Node *newNode = new Node(domain, ip);
            addFront(newNode);
            onMissInserted(newNode);
            return ip;
        }
    }

    virtual void printCache() {
        std::cout << "\n[CacheManager] capacity=" << capacity << ", size=" << size << "\n";
        Node *cur = head;
        while (cur) {
            std::cout << "  " << cur->domain << " -> " << cur->ip
                      << " [freq=" << cur->frequency << "]\n";
            cur = cur->next;
        }
    }

protected:
    virtual void onHit(Node *node) { (void)node; /* no-op by default */ }
    virtual void onMissInserted(Node *node) { (void)node; /* no-op by default */ }
    virtual void evict() = 0;  // pure virtual => must implement

    void addFront(Node *node) {
        node->prev = nullptr;
        node->next = head;
        if (head) {
            head->prev = node;
        }
        head = node;
        if (!tail) {
            tail = node;
        }
        size++;
    }

    void removeNode(Node *node) {
        if (!node) return;
        if (node->prev) node->prev->next = node->next;
        else head = node->next;
        if (node->next) node->next->prev = node->prev;
        else tail = node->prev;
        delete node;
        size--;
    }

    void moveToFront(Node *node) {
        if (!node || node == head) return;
        if (node->prev) node->prev->next = node->next;
        if (node->next) node->next->prev = node->prev;
        if (node == tail) tail = node->prev;
        node->prev = nullptr;
        node->next = head;
        if (head) head->prev = node;
        head = node;
    }

    Node *findNode(const std::string &domain) {
        Node *cur = head;
        while (cur) {
            if (cur->domain == domain) {
                return cur;
            }
            cur = cur->next;
        }
        return nullptr;
    }

    void clearAll() {
        Node *cur = head;
        while (cur) {
            Node *tmp = cur;
            cur = cur->next;
            delete tmp;
        }
        head = tail = nullptr;
        size = 0;
    }
};

class LRUCacheManager : public CacheManager {
public:
    LRUCacheManager(int cap, DNSManager *dnsPtr)
        : CacheManager(cap, dnsPtr) {}

    virtual ~LRUCacheManager() {}

protected:
    void evict() override {
        // remove tail
        if (tail) {
            removeNode(tail);
        }
    }

    void onHit(Node *node) override {
        moveToFront(node);
    }
};

/*******************************************************
 * Q1 a. LFUCacheManager inherits from CacheManager
 *******************************************************/
class LFUCacheManager : public CacheManager {
public:
    LFUCacheManager(int cap, DNSManager *dnsPtr)
        : CacheManager(cap, dnsPtr) {}

    virtual ~LFUCacheManager() {}

protected:
    void evict() override {
        if (!head) return;
        int minFreq = head->frequency;
        for (Node *cur = head; cur; cur = cur->next) {
            if (cur->frequency < minFreq) {
                minFreq = cur->frequency;
            }
        }
        Node *candidate = nullptr;
        for (Node *cur = tail; cur; cur = cur->prev) {
            if (cur->frequency == minFreq) {
                candidate = cur;
                break;
            }
        }
        if (candidate) removeNode(candidate);
    }

};

/*******************************************************
 * Q1 b. LIFOCacheManager inherits from CacheManager
 *******************************************************/
class LIFOCacheManager : public CacheManager {
public:
    LIFOCacheManager(int cap, DNSManager *dnsPtr)
        : CacheManager(cap, dnsPtr) {}

    virtual ~LIFOCacheManager() {}

protected:
    void evict() override {
        // remove head
        if (head) {
            removeNode(head);
        }
    }

    void onHit(Node *node) override {
        // LIFO doesn't reorder on hit
        (void)node; // no-op
    }
};

/*******************************************************
 * main():
 * Demonstrates:
 *   1) Basic DNS + LRU
 *   2) Basic DNS + LFU
 *   3) Basic DNS + LIFO
 *   4) Distributed DNS + LRU
 *   5) Enhanced Distributed DNS + LFU
 *******************************************************/
int main() {
    try {
        std::cout << "===== Assignment 3 Demonstration (with virtual) =====\n";

        /************************************************
         * 1) Basic DNS + LRU
         ************************************************/
        {
            // Recreate dns.txt
            {
                std::ofstream fout("dns.txt", std::ios::trunc);
                fout << "www.apple.com=17.253.144.10\n"
                     << "www.google.com=8.8.8.8\n"
                     << "www.reddit.com=151.101.1.140\n";
            }
            DNSManager dns;
            LRUCacheManager lru(3, &dns);

            std::cout << "\n[1) Basic DNS + LRU] Fill cache:\n";
            lru.getIPAddress("www.apple.com");
            lru.getIPAddress("www.google.com");
            lru.getIPAddress("www.reddit.com");
            lru.printCache();

            std::cout << "\nAccess google => LRU move front:\n";
            lru.getIPAddress("www.google.com");
            lru.printCache();

            std::cout << "\nAdd microsoft => force eviction of tail:\n";
            {
                std::ofstream app("dns.txt", std::ios::app);
                app << "www.microsoft.com=20.84.181.62\n";
            }
            lru.getIPAddress("www.microsoft.com");
            lru.printCache();

            dns.printDNSFile();
        }

        /************************************************
         * 2) Basic DNS + LFU
         ************************************************/
        {
            {
                std::ofstream fout("dns.txt", std::ios::trunc);
                fout << "www.apple.com=17.253.144.10\n"
                     << "www.google.com=8.8.8.8\n"
                     << "www.reddit.com=151.101.1.140\n"
                     << "www.microsoft.com=20.84.181.62\n";
            }
            DNSManager dns;
            LFUCacheManager lfu(3, &dns);

            std::cout << "\n[2) Basic DNS + LFU]\n";
            lfu.getIPAddress("www.apple.com");   // freq=1
            lfu.getIPAddress("www.google.com");  // freq=1
            lfu.getIPAddress("www.reddit.com");  // freq=1
            // Bump google
            lfu.getIPAddress("www.google.com");  // freq=2
            lfu.getIPAddress("www.google.com");  // freq=3
            // Bump apple
            lfu.getIPAddress("www.apple.com");   // freq=2
            lfu.printCache();

            std::cout << "\nAdd microsoft => must evict min freq => reddit.\n";
            lfu.getIPAddress("www.microsoft.com");
            lfu.printCache();
        }

        /************************************************
         * 3) Basic DNS + LIFO
         ************************************************/
        {
            {
                std::ofstream fout("dns.txt", std::ios::trunc);
                fout << "www.apple.com=17.253.144.10\n"
                     << "www.google.com=8.8.8.8\n"
                     << "www.reddit.com=151.101.1.140\n";
            }
            DNSManager dns;
            LIFOCacheManager lifo(3, &dns);

            std::cout << "\n[3) Basic DNS + LIFO]\n";
            lifo.getIPAddress("www.apple.com");
            lifo.getIPAddress("www.google.com");
            lifo.getIPAddress("www.reddit.com");
            lifo.printCache();

            std::cout << "\nAdd microsoft => LIFO evicts the node at head => reddit.\n";
            {
                std::ofstream app("dns.txt", std::ios::app);
                app << "www.microsoft.com=20.84.181.62\n";
            }
            lifo.getIPAddress("www.microsoft.com");
            lifo.printCache();
        }

        /************************************************
         * 4) Distributed DNS + LRU
         ************************************************/
        {
            // create dns1.txt, dns2.txt, dns3.txt
            {
                std::ofstream f1("dns1.txt", std::ios::trunc);
                f1 << "apple=17.253.144.10\nairbnb=13.249.87.99\n";
                std::ofstream f2("dns2.txt", std::ios::trunc);
                f2 << "microsoft=20.84.181.62\nreddit=151.101.1.140\n";
                std::ofstream f3("dns3.txt", std::ios::trunc);
                f3 << "stackoverflow=151.101.1.69\nzillow=104.69.235.34\n";
            }

            DistributedDNSManager ddns;
            LRUCacheManager lru(4, &ddns);

            std::cout << "\n[4) Distributed DNS + LRU]\n";
            ddns.printDNSFile();

            // look up a few
            lru.getIPAddress("apple");
            lru.getIPAddress("reddit");
            lru.getIPAddress("zillow");
            lru.getIPAddress("stackoverflow");
            lru.printCache();

            // add 'instagram' => A..I => dns1.txt
            ddns.addOrUpdateDNS("instagram","3.3.3.3");
            ddns.printDNSFile();

            std::cout << "\nCheck instagram in LRU:\n";
            lru.getIPAddress("instagram");
            lru.printCache();
        }

        /************************************************
         * 5) Enhanced Distributed DNS + LFU
         ************************************************/
        {
            {
                std::ofstream f1("dns1.txt", std::ios::trunc);
                f1 << "apple=17.253.144.10\n";
                std::ofstream f2("dns2.txt", std::ios::trunc);
                f2 << "microsoft=20.84.181.62\n";
                std::ofstream f3("dns3.txt", std::ios::trunc);
                f3 << "stackoverflow=151.101.1.69\n";
            }

            EnhancedDistributedDNSManager eddns;
            LFUCacheManager lfu(3, &eddns);

            std::cout << "\n[5) Enhanced Dist. DNS + LFU]\n";
            eddns.printDNSFile();

            std::cout << "Add 'google' => goes to smallest file:\n";
            eddns.addOrUpdateDNS("google","8.8.8.8");
            eddns.printDNSFile();

            std::cout << "Add 'zoom' => also goes to smallest:\n";
            eddns.addOrUpdateDNS("zoom","9.9.9.9");
            eddns.printDNSFile();

            // usage
            lfu.getIPAddress("apple");
            lfu.getIPAddress("google");
            lfu.getIPAddress("zoom");
            // Bump google freq
            lfu.getIPAddress("google");
            lfu.printCache();

            std::cout << "\nAdd 'reddit' => forcing eviction (LFU)\n";
            eddns.addOrUpdateDNS("reddit","151.101.1.140");
            lfu.getIPAddress("reddit");
            lfu.printCache();

            std::cout << "\nFinal distribution:\n";
            eddns.printDNSFile();
        }

        std::cout << "\n===== End of Assignment 3 Demo =====\n";
    }
    catch (const std::exception &e) {
        std::cerr << "\n*** Caught exception: " << e.what() << "\n";
    }

    return 0;
}
