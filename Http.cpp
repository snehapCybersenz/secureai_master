#include "HttpConnection.h"
#include <stdexcept>

HttpConnection::HttpConnection() {
	curl_global_init(CURL_GLOBAL_DEFAULT);
	curl = curl_easy_init();
	if (!curl) {
		throw std::runtime_error("Failed to initialize CURL");
	}
}

HttpConnection::~HttpConnection() {
	if (curl) {
		curl_easy_cleanup(curl);
	}
	curl_global_cleanup();
}

std::string HttpConnection::post(const std::string& url, const std::string& jsonPayload) {
	if (!curl) throw std::runtime_error("CURL not initialized");

	std::string resp;
	struct curl_slist* headers = nullptr;
	headers = curl_slist_append(headers, "Content-Type: application/json");

	curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
	curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
	curl_easy_setopt(curl, CURLOPT_POSTFIELDS, jsonPayload.c_str());
	curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, http_write_callback);
	curl_easy_setopt(curl, CURLOPT_WRITEDATA, &resp);

	CURLcode status = curl_easy_perform(curl);
	curl_slist_free_all(headers);

	if (status != CURLE_OK) {
		throw std::runtime_error(std::string("CURL error: ") + curl_easy_strerror(status));
	}
	return resp;
}

std::string HttpConnection::get(const std::string& url) {
	if (!curl) throw std::runtime_error("CURL not initialized");

	std::string resp;
	curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
	curl_easy_setopt(curl, CURLOPT_HTTPGET, 1L);
	curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, http_write_callback);
	curl_easy_setopt(curl, CURLOPT_WRITEDATA, &resp);

	CURLcode status = curl_easy_perform(curl);

	if (status != CURLE_OK) {
		throw std::runtime_error(std::string("CURL error: ") + curl_easy_strerror(status));
	}

	return resp;
}

size_t HttpConnection::http_write_callback(char* data_ptr, size_t size, size_t data_size, void* client_data) {
	std::string* resp = static_cast<std::string*>(client_data);
	resp->append(data_ptr, size * data_size);
	return size * data_size;
}
