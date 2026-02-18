#ifndef __HEARTBEAT_H__
#define __HEARTBEAT_H__

#include <cstdint>
#include <string>

const std::string CONTROLLER_CONFIG_FILEPATH = "./controller_config.json"; //Change this path once file location is fianalized 
const std::string REGISTRATION_URL = "/api/v1/ingest/devices/register";
const std::string AUTHENTICATION_URL = "/api/v1/ingest/devices/register";

class ControllerConfig{
protected:
	std::string controller_url;
	std::string application_key;
	std::string device_name;
	std::string device_token;
	std::string device_id;
	uint64_t heartbeat_interval;
	uint64_t data_sync_interval;
	bool save_controller_config(std::string controller_config_filepath);
public:
	bool load_controller_config(std::string controller_config_filepath);
	bool update_controller_config(std::string device_token, std::string device_id);
	void print_controller_config(void);
};

class DeviceInfo{
protected:
	std::string local_device_name; // Confirm if rhis and device name in controller config is same
	std::string hostname;
	std::string ip_address;
	std::string operating_system;
	std::string arch;
	std::string device_fingerprint;
	std::string public_key;
	std::string organization_id;
};

class Device : public ControllerConfig, public DeviceInfo{
private:
	bool device_registered;
public:
	bool initialize_device_info();
	bool register_device(void);
	void perform_device_registration(void);
	void authenticate_device(void);
	bool generate_device_fingerprint(void);
	void print_device_config(void);
};

#endif