#include "Insta.h"
#include <iostream>
#include <chrono>
#include <ctime>

// === ≈⁄œ«œ«   «—ÌŒ «‰ Â«¡ «·«‘ —«ﬂ ===
// ·ÊÌœ° Â‰«  ﬂœ—  €Ì— «· «—ÌŒ »”ÂÊ·…
const int EXP_YEAR = 2025;  // «·”‰…
const int EXP_MONTH = 12;   // «·‘Â—
const int EXP_DAY = 21;     // «·ÌÊ„

std::map<std::string, Insta> infomap;
std::set<std::string> errorMessages;

// œ«·… «· Õﬁﬁ „‰ «·«‘ —«ﬂ
void checkExpiration() {
    // «·Õ’Ê· ⁄·Ï «·Êﬁ  «·Õ«·Ì
    auto now = std::chrono::system_clock::now();
    std::time_t now_c = std::chrono::system_clock::to_time_t(now);
    struct std::tm* current_tm = std::localtime(&now_c);

    // ≈⁄œ«œ Êﬁ  «·«‰ Â«¡
    std::tm expiry_tm = {};
    expiry_tm.tm_year = EXP_YEAR - 1900; // «·”‰Ê«   Õ”» „‰ 1900
    expiry_tm.tm_mon = EXP_MONTH - 1;    // «·√‘Â—  »œ√ „‰ 0 (Ì‰«Ì— = 0)
    expiry_tm.tm_mday = EXP_DAY;

    //  ÕÊÌ· Êﬁ  «·«‰ Â«¡ ·‰Ÿ«„ «·Êﬁ  ··„ﬁ«—‰…
    std::time_t expiry_time = std::mktime(&expiry_tm);

    // Õ”«» «·›—ﬁ »«·ÀÊ«‰Ì
    double seconds_diff = std::difftime(expiry_time, now_c);

    if (seconds_diff <= 0) {
        // «‰ ÂÏ «·Êﬁ 
        std::cout << "\n============================================\n";
        std::cout << "[!] Subscription ended on: " << EXP_DAY << "/" << EXP_MONTH << "/" << EXP_YEAR << "\n";
        std::cout << "============================================\n";
        std::cout << "Press any key to exit...";
        getchar();
        exit(0); // ≈€·«ﬁ «·»—‰«„Ã ›Ê—«
    }
    else {
        // „« “«· «·«‘ —«ﬂ ›⁄«·«
        int days_left = static_cast<int>(seconds_diff / (60 * 60 * 24));
        std::cout << "[+] Subscription Status: Active\n";
        std::cout << "[+] Days remaining: " << days_left << " days\n";
        std::cout << "--------------------------------------------\n";
    }
}

void successMessage(const std::string& target) {
    std::string text = "@" + target + " has been successfully claimed.";
    int len = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, NULL, 0);
    std::vector<wchar_t> buffer(len);
    MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, buffer.data(), len);
    MessageBox(NULL, buffer.data(), TEXT("You Duz It! Follow @vvree on Insta for more"), MB_ICONINFORMATION | MB_OK);
}


void claim() {
    while (true) {
        try {
            Insta ig;
            std::string session = get_session();
            std::string target = get_user();
            if (infomap.count(session)) {
                ig = infomap[session];
            }
            else {
                ig.setSession(session);
                if (!ig.profileInfo()) { ig.removeSelf(); continue; };
                infomap[session] = ig;
            }
            ig.claimUser(target);
            if (!ig.isClaimed()) {
                std::lock_guard<std::mutex> lock(print_lock);
                std::cout << redText("[-] Failed to claim user: " + target + " | Response: " + std::to_string(ig.lastCode())) << "\n";
            }
            else {
                std::lock_guard<std::mutex> lock(print_lock);
                std::cout << greenText("[+] Successfully claimed user: " + target) << "\n";
                Discord::send(target);
                std::thread t(successMessage, target);
                t.detach();
                ig.removeSelf();
                infomap.erase(session);
                break;

            }
        }
        catch (std::exception& e) {
            std::lock_guard<std::mutex> lock(print_lock);
            if (errorMessages.find(e.what()) == errorMessages.end()) {
                errorMessages.insert(e.what());
                //std::cout << e.what();

            }
            break;
        }
    }


}

void start(int& num_threads) {
    std::vector<std::thread> threads;
    std::thread checker(track_requests);
    checker.detach();
    for (int i = 0; i < num_threads; i++) {
        threads.push_back(std::thread(claim));
    }
    for (auto& thread : threads) {
        thread.join();
    }


}


void claimer() {
    int num_threads;
    clear_screen();

    // «” œ⁄«¡ œ«·… «· Õﬁﬁ „‰ «· «—ÌŒ Â‰« ﬁ»· √Ì ‘Ì¡
    checkExpiration();

    std::cout << "[+] Welcome to AutoMG \n\n";
    try {
        load();
        std::cout << "[-] Loaded " << users.size() << " target users and " << sessions.size() << " sessions!\n";
        std::cout << "[+] Enter the number of threads to create: ";
        std::cin >> num_threads;
        start(num_threads);
        for (const auto& element : errorMessages) {
            std::cout << element << "\n";
        }
    }
    catch (std::exception& e) { std::cout << e.what(); }
}


int main() {

    claimer();
    std::puts("\nPress any key to exit...");
    getchar();

    return 0;
}
