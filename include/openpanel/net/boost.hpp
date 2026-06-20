#pragma once

#include "client.hpp"

namespace OpenPanel{

	class BoostHttpClient : public HttpClient {
	public:
		void MakeRequest(HttpClientMethod method, const std::string &hostname, const std::string &path, const std::map<std::string, std::string> &headers, std::string &&body, ResultCallbackType &&complete)override;
	};

}//namespace OpenPanel::
