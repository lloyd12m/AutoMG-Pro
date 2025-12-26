
#include "Insta.h"



//Properties
std::map<std::string, std::string> Insta::headers() {
    std::map<std::string, std::string>  headers;
    headers["authority"] = "www.instagram.com";
    headers["accept"] = "*/*";
    headers["accept-language"] = "en-US,en;q=0.9";
    headers["content-type"] = "application/x-www-form-urlencoded";
    headers["origin"] = "https://www.instagram.com";
    headers["referer"] = "https://www.instagram.com/accounts/edit/";
    headers["sec-ch-prefers-color-scheme"] = "light";
    headers["sec-ch-ua"] = "\"Google Chrome\";v=\"111\", \"Not(A:Brand\";v=\"8\", \"Chromium\";v=\"111\"";
    headers["sec-ch-ua-mobile"] = "?0";
    headers["sec-ch-ua-platform"] = "\"Windows\"";
    headers["sec-fetch-dest"] = "empty";
    headers["sec-fetch-mode"] = "cors";
    headers["sec-fetch-site"] = "same-origin";
    headers["user-agent"] = "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/111.0.0.0 Safari/537.36";
    headers["viewport-width"] = "786";
    headers["x-asbd-id"] = "198387";
    headers["x-ig-app-id"] = "936619743392459";
    headers["x-ig-www-claim"] = "hmac.AR35ZY1oKWXPBETIz1GpEnCQPS5uwDBHWhRCGmvFXDC9bmwl";
    headers["x-instagram-ajax"] = "1007164808";
    headers["x-requested-with"] = "XMLHttpRequest";
    if (!this->csrf.empty()) { headers["x-csrftoken"] = this->csrf; }
    return headers;
}


//Attributes


bool Insta::isClaimed() {
    return this->claimed;
}


int Insta::lastCode() {
    return this->last_response.status_code;
}

std::string Insta::lastText() {
    return this->last_response.text;
}

Response Insta::lastResponse() {
    return this->last_response;
}

std::string Insta::userId() {
    std::string substr = "";
    std::size_t pos = this->session.find("%");

    if (pos != std::string::npos) {
        substr = this->session.substr(0, pos);
    }
    return substr;
}



//Maain funcs

void Insta::setSession(const std::string& session) {
    this->session = session;
    this->getData();
    this->requests.cookies["sessionid"] = session;
    this->requests.cookies["ds_user_id"] = this->userId();
}

bool Insta::sendRequest(const std::string& url, const std::string& data) {
    Response response;
    std::string proxy;
    std::map<std::string, std::string> headers = this->headers();
    this->requests.cookies.erase("csrftoken"); //Dont fix what aint broke
    if (this->use_proxies) { proxy = random_proxy();}
    if (data.empty()) {
        response = this->requests.get(url, headers, proxy);
        while (response.status_code == 0) {
            response = this->requests.get(url, headers, proxy);
        };
        
    }
    else {
        response = this->requests.post(url, headers, data, proxy);
        while (response.status_code == 0) {
            response = this->requests.post(url, headers, data, proxy);
        };
    }
    this->last_response = response;
    this->handleErrors();
    return (response.status_code == 200 && !response.json.is_null());
}


void Insta::claimUser(const std::string& username) {
    std::string url = "https://www.instagram.com/api/v1/web/accounts/edit/";
    std::map<std::string, std::string> data;
    data["username"] = username;
    data["first_name"] = this->full_name;
    data["email"] = this->email;
    data["phone_number"] = this->phone;
    data["biography"] = this->bio;
    data["external_url"] = this->external_url;
    data["chaining_enabled"] = "on";
    if (this->sendRequest(url,sign(data))) {
        this->claimed = true;
        this->target = username;
    }
    else {
        //this->lastResponse().print();
    }
   
}

bool Insta::profileInfo() {
    std::string url = "https://www.instagram.com/api/v1/accounts/edit/web_form_data/";
    if (this->sendRequest(url)) {

        this->full_name = this->last_response.json["form_data"]["first_name"];
        this->email = this->last_response.json["form_data"]["email"];
        this->username = this->last_response.json["form_data"]["username"];
        this->phone = this->last_response.json["form_data"]["phone_number"];
        this->external_url = this->last_response.json["form_data"]["external_url"];
        return true;
    }
    else {
        return false;
    }
    
}


void Insta::getData() {
    this->sendRequest("https://www.instagram.com/data/shared_data/");
    this->csrf = this->last_response.json["config"]["csrf_token"];
    this->requests.cookies["csrftoken"] = this->csrf;
}



//Utils
void Insta::handleErrors() {
    std::size_t pos = this->last_response.text.find("/suspended");
    std::size_t rated = this->last_response.text.find("generic_request_error");
    
    if (rated != std::string::npos) {
        throw std::runtime_error("[!] You are rate-limited! Please enable proxies...");
    }
    else if (this->last_response.status_code == 403 || pos != std::string::npos) {
        if (this->is_logged_in) {
            std::cout << "[!] " + this->username + "has been logged out. \n";
        }
    }

}


void Insta::removeSelf() {
    std::lock_guard<std::mutex> lockGuard(file_lock);
    if (this->claimed) {
        std::ofstream file("claims.txt", std::ios::app);
        if (file.is_open()) {
            file << this->target + ": " + this->session + "\n";
            file.close();
        }

    }
    std::fstream usersFile("users.txt", std::ios::in | std::ios::out);
    if (!usersFile.is_open()) {
        return;
    }


    std::fstream sessionsFile("sessions.txt", std::ios::in | std::ios::out);
    if (!sessionsFile.is_open()) {
        return;
    }


    std::string line;
    std::ofstream tempFile("temp.txt");
    while (std::getline(sessionsFile, line)) {
        if (line != this->session) {
            tempFile << line << std::endl;
        }
    }
    sessionsFile.close();
    tempFile.close();
    std::remove("sessions.txt");
    std::rename("temp.txt", "sessions.txt");


    std::ofstream tempFile2("temp.txt");
    while (std::getline(usersFile, line)) {
        if (line != this->target) {
            tempFile2 << line << std::endl;
        }
    }
    usersFile.close();
    tempFile2.close();
    std::remove("users.txt");
    std::rename("temp.txt", "users.txt");

}
