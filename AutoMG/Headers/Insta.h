#pragma once
#include <iostream>
#include "Requests.h"
#include "Utils.h"
#include "Discord.h"

class Insta {
public:
	Response lastResponse();
	Requests::Session requests;
	bool use_proxies = true;
	std::string userId();
	std::string lastText();
	int lastCode();
	bool isClaimed();

	bool profileInfo();
	void removeSelf();
	void handleErrors();
	void claimUser(const std::string& username);
	void setSession(const std::string& session);

	bool sendRequest(const std::string& url, const std::string& data = "");
	Insta(std::string session) { this->session = session; this->requests.cookies["sessionid"] = session; this->requests.cookies["ds_user_id"] = this->userId();}
	Insta() {}
	
	

private:
	bool claimed = false;
	bool is_logged_in = false;
	std::string session;
	std::string username;

	std::string email;
	std::string phone;
	std::string full_name;
	std::string external_url;

	std::string target;
	std::string csrf;
	std::string bio = " (@vvree) Lloyd Duz It :)";
	std::map<std::string, std::string>  headers();
	Response last_response;

	void getData();



};

