#include "openpanel/net/client.hpp"
#include <cassert>

namespace {
	// Split "https://host/base" into the scheme+host the backend connects to and
	// the leading path ("/base"), so a self-hosted base like ".../api" survives
	// and "/track" is appended to it rather than mangled into the hostname.
	void SplitUrl(const std::string& url, std::string& origin, std::string& base_path){
		std::string::size_type scheme = url.find("://");
		std::string::size_type host_start = scheme == std::string::npos ? 0 : scheme + 3;

		std::string::size_type slash = url.find('/', host_start);
		if (slash == std::string::npos) {
			origin = url;
			base_path.clear();
		} else {
			origin = url.substr(0, slash);
			base_path = url.substr(slash);
		}

		while (!base_path.empty() && base_path.back() == '/')
			base_path.pop_back();
	}
}

void OpenPanel::HttpClient::PostEvent(const std::string& url, const std::string& client_id, const std::string& client_secret, const Event& event, ResultCallbackType &&callback){
	std::map<std::string, std::string> headers = {
		{"openpanel-client-id", client_id},
		{"openpanel-client-secret", client_secret},
		{"Content-Type", "application/json"}
	};

	if (event.UserAgent.size())
		headers["User-Agent"] = event.UserAgent;

	std::string origin;
	std::string base_path;
	SplitUrl(url, origin, base_path);

	std::string body = event.ToJson();

	MakeRequest(HttpClientMethod::Post, origin, base_path + "/track", headers, std::move(body), std::move(callback));
}

const char* OpenPanel::ToString(HttpClientMethod method){
	if(method == HttpClientMethod::Post)
		return "POST";

	assert(false);
	return "<None>";
}

const char* OpenPanel::ToString(HttpError error){
	switch(error){
	case HttpError::None:      return "None";
	case HttpError::Connect:   return "Connect";
	case HttpError::Timeout:   return "Timeout";
	case HttpError::Tls:       return "Tls";
	case HttpError::Transport: return "Transport";
	case HttpError::Canceled:  return "Canceled";
	}

	return "Unknown";
}
