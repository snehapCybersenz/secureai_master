#ifndef __HEARTBEAT_H__
#define __HEARTBEAT_H__


#include <string>
#include <curl/curl.h>

class HttpConnection {
private:
	CURL* curl;
	static size_t http_write_callback(char* data_ptr, size_t size, size_t data_size, void* client_data);

public:
	HttpConnection();
	~HttpConnection();
	std::string post(const std::string& url, const std::string& jsonPayload);
	std::string get(const std::string& url);
};

#endif