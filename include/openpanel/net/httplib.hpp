#pragma once

#include "openpanel/net/client.hpp"

namespace OpenPanel{

	class HttplibHttpClient : public HttpClient{
	public:
		void MakeRequest(HttpClientMethod method, const std::string &hostname, const std::string &path, const std::map<std::string, std::string> &headers, std::string &&body, ResultCallbackType &&complete)override;
	};

}//namespace OpenPanel::
