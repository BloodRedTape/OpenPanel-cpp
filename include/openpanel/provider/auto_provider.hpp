#pragma once

#include "openpanel/provider/manual_provider.hpp"

namespace OpenPanel{

	class AutoProvider: public ManualProvider{
	public:
		AutoProvider(std::unique_ptr<HttpClient> &&client, const std::string &client_id, const std::string &client_secret, const std::string &url);

		void RecordEvent(Event &&event)override;
	};

}//namespace OpenPanel::
