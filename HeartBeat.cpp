// HeartBeat.cpp : This file contains the 'main' function. Program execution begins and ends there.

#include <iostream>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <cstddef>
#include <winsock2.h>
#include <openssl/sha.h>

#include "HeartBeat.h"
#include "json.hpp"
#pragma comment(lib, "ws2_32.lib")

Device this_device;

const std::string TEMP_TOKEN = "TEMP_TOKEN_XYZ_1";
const std::string TEMP_ID = "TEMP_ID_XYZ_1";

int main() {
	// Load controller configuration from config file
	this_device.load_controller_config(CONTROLLER_CONFIG_FILEPATH);
	// Update controller config
	this_device.update_controller_config(TEMP_TOKEN, TEMP_ID);
	// Print controller config
	//this_device.print_controller_config();
	// Print device config
	//this_device.print_device_config();
	// Initialize device info
	this_device.initialize_device_info();
	// Print device config after Initialization
	//this_device.print_device_config();
	// Register device
	this_device.register_device();

	std::cout << std::endl;
	return 0;
}

bool ControllerConfig::load_controller_config(std::string controller_config_filepath) {
	std::cout << "\nIn load function!" << std::endl;
	std::cout << "Controller cofig filepath : " << controller_config_filepath << std::endl;

	using json = nlohmann::json;
	std::ifstream file(controller_config_filepath);
	json controller_config_json = json::parse(file);
	std::cout << "Controller cofig : " << controller_config_json << std::endl;

	controller_url = controller_config_json["controller_url"];
	application_key = controller_config_json["application_key"];
	device_name = controller_config_json["device_name"];
	device_token = controller_config_json["device_token"];
	device_id = controller_config_json["device_id"];
	heartbeat_interval = controller_config_json["heartbeat_interval"];
	data_sync_interval = controller_config_json["data_sync_interval"];

	return true;
}

bool ControllerConfig::update_controller_config(std::string token, std::string id) {
	std::cout << "\nIn update function!" << std::endl;

	device_token = token;
	device_id = id;

	std::cout << "Updated : " << "device_token : " << device_token << " , device_id : " << device_id << std::endl;

	// Save updated values to config file
	this_device.save_controller_config(CONTROLLER_CONFIG_FILEPATH);
	return true;
}

bool ControllerConfig::save_controller_config(std::string controller_config_filepath) {
	std::cout << "\nIn save config function!" << std::endl;

	using json = nlohmann::json;
	json controller_config_json = nullptr;

	controller_config_json = json{
			{"controller_url", controller_url},
			{"application_key", application_key },
			{"device_name", device_name},
			{"device_token", device_token},
			{"device_id", device_id},
			{"heartbeat_interval", heartbeat_interval},
			{"data_sync_interval", data_sync_interval}
	};

	std::ofstream file(controller_config_filepath);
	file << controller_config_json << std::endl;

	std::cout << "Updated Controller cofig : " << controller_config_json << std::endl;
	return true;
}

void ControllerConfig::print_controller_config() {
	std::cout << "\nIn print function!" << std::endl;
	std::cout << "controller_url : " << controller_url << std::endl;
	std::cout << "application_key : " << application_key << std::endl;
	std::cout << "device_name : " << device_name << std::endl;
	std::cout << "device_token : " << device_token << std::endl;
	std::cout << "device_id : " << device_id << std::endl;
	std::cout << "heartbeat_interval : " << heartbeat_interval << std::endl;
	std::cout << "data_sync_interval : " << data_sync_interval << std::endl;
}

bool Device::initialize_device_info() {
	std::cout << "\nIn Initialize device info function!" << std::endl;
	char temp_data[256];

	//Get device name
	local_device_name = "unknown";

	//Get hostname or computer name
	WSADATA wsa_data;
	if (WSAStartup(MAKEWORD(2, 2), &wsa_data) != 0) {
		std::cout << "WSAStartup failed." << std::endl;
		//return false;
	}
	if (gethostname(temp_data, sizeof(temp_data)) == 0) {
		//std::cout << "Hostname: " << temp_data << std::endl;
	}
	else {
		std::cout << "Error retrieving hostname." << std::endl;
		hostname = "unknown";
	}
	WSACleanup();
	hostname.assign(temp_data);

	//Get IP Address
	ip_address = "unknown";

	//Get OS information
	if (GetEnvironmentVariableA("OS", temp_data, sizeof(temp_data))) {
		//std::cout << "OS: " << temp_data << std::endl;
	}
	operating_system.assign(temp_data);

	//Get architecture details
	if (GetEnvironmentVariableA("PROCESSOR_ARCHITECTURE", temp_data, sizeof(temp_data))) {
		//std::cout << "Architecture: " << temp_data << std::endl;
	}
	arch.assign(temp_data);

	//Set device fingerprint
	device_fingerprint = "";

	//Set public key
	public_key = "";

	//Set org id
	organization_id = "";

	//Set device registration status
	device_registered = false;

	return true;
}

bool Device::register_device() {
	std::cout << "\nIn Register device function!" << std::endl;
	if (this_device.device_registered == true /*&& this_device.device_token != ""*/) {
		std::cout << "Device already registered, attempting authentication...!" << std::endl;
		this_device.authenticate_device();
	}
	else {
		std::cout << "Registering device with SecureAI Controller..." << std::endl;
		this_device.perform_device_registration();
		this_device.device_registered = true;
	}

	std::cout << "device_registered : " << device_registered << std::endl;
	return true;
}

void Device::perform_device_registration() {
	std::cout << "\nIn Perform device registration function!" << std::endl;
	HttpConnection http_conn;

	if (this_device.generate_device_fingerprint()) {
		std::cout << "Success" << std::endl;
		const std::string& os = operating_system + " " + arch;
		const std::string& url = controller_url + REGISTRATION_URL;
		
		std::string reg_req_json = R"({
			"device_name": local_device_name,
			"hostname": hostname,
			"ip_address": null,
			"operating_system": os,
			"application_key": application_key,
			"device_fingerprint": device_fingerprint,
			"public_key": null
		})";

		std::string resp = http_conn.post(url, reg_req_json);
		std::cout << "POST Response: " << resp << std::endl;

		if (resp) {
			using json = nlohmann::json;
			json reg_resp_json = json::parse(resp);
			std::cout << "Reg response : " << reg_resp_json << std::endl;
			device_token = reg_resp_json["device_token"];
			device_id = reg_resp_json["device_id"];
			// Save updated values to config file
			this_device.save_controller_config(CONTROLLER_CONFIG_FILEPATH);
		}else {
			std::cout << "Device registration failed" << std::endl;
		}
	}
	else {
		std::cout << "Failure" << std::endl;
	}
}

void Device::authenticate_device() {
	std::cout << "\nIn Authenticate device function!" << std::endl;

	using json = nlohmann::json;
	json auth_req_json = nullptr;

	auth_req_json = json{
			{"device_token", device_token},
			{"device_fingerprint", device_fingerprint},
	};
	const std::string& url = controller_url + AUTHENTICATION_URL;

	std::string resp = http_conn.post(url, auth_req_json);
	std::cout << "POST Response: " << resp << std::endl;
	if (resp) {
		std::cout << "Device authenticated successfully!" << std::endl;
	} else {
		std::cout << "Device authentication failed" << std::endl;
	}
}

bool Device::generate_device_fingerprint() {
	std::cout << "\nIn Generate device fingerprint function!" << std::endl;

	std::stringstream hash_ss;
	unsigned char temp_hash[SHA256_DIGEST_LENGTH];
	const std::string& temp_fingerprint_data = hostname + "-" + operating_system + "-" + arch;
	std::cout << "temp_fingerprint_data : " << temp_fingerprint_data << std::endl;

	/* 1st layer encryption */
	SHA256((unsigned char*)temp_fingerprint_data.c_str(), temp_fingerprint_data.size(), temp_hash);
	for (int i = 0; i < SHA256_DIGEST_LENGTH; ++i) {
		hash_ss << std::hex << std::setw(2) << std::setfill('0') << (int)temp_hash[i];
	}
	std::cout << "calculated hash 1 : " << hash_ss.str() << std::endl;

	/* 2nd layer encryption */
	const std::string& first_hash_data = hash_ss.str();
	hash_ss.str("");
	hash_ss.clear();
	memset(temp_hash, '\0', SHA256_DIGEST_LENGTH);

	SHA256((unsigned char*)first_hash_data.c_str(), first_hash_data.size(), temp_hash);
	for (int i = 0; i < SHA256_DIGEST_LENGTH; ++i) {
		hash_ss << std::hex << std::setw(2) << std::setfill('0') << (int)temp_hash[i];
	}
	std::cout << "calculated hash 2 : " << hash_ss.str() << std::endl;

	/* Final device fingerprint */
	device_fingerprint = hash_ss.str();
	std::cout << "device_fingerprint : " << device_fingerprint << std::endl;
	return true;
}

void Device::print_device_config() {
	std::cout << "\nIn print device info function!" << std::endl;
	std::cout << "device_name : " << local_device_name << std::endl;
	std::cout << "hostname : " << hostname << std::endl;
	std::cout << "ip_address : " << ip_address << std::endl;
	std::cout << "operating_system : " << operating_system << std::endl;
	std::cout << "arch : " << arch << std::endl;
	std::cout << "device_fingerprint : " << device_fingerprint << std::endl;
	std::cout << "public_key : " << public_key << std::endl;
	std::cout << "organization_id : " << organization_id << std::endl;
	std::cout << "device_registered : " << device_registered << std::endl;
}