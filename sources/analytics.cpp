#include "openpanel/analytics.hpp"
#include "openpanel/provider/auto_provider.hpp"
#include <chrono>
#include <sstream>
#include <iomanip>

OpenPanel::Analytics::Analytics(std::unique_ptr<Provider> &&provider):
	m_Provider(std::move(provider))
{
	if(m_Provider)
		m_Provider->SetLog(Provider::LogFunctionType(m_LogFunction));
}

OpenPanel::Analytics::Analytics(std::unique_ptr<HttpClient> &&client, const std::string &client_id, const std::string &client_secret, const std::string &api_url):
	Analytics(
		std::make_unique<AutoProvider>(std::move(client), client_id, client_secret, api_url)
	)
{}

void OpenPanel::Analytics::Track(const std::string& event_name, const std::vector<Property>& properties) {
	Event event;
	event.Type = EventType::Track;
	event.Name = event_name;
	event.TimeStamp = GetCurrentTimestamp();
	event.ProfileId = m_ProfileId;

	// Global properties first, then per-call ones so explicit values override.
	event.Properties = m_GlobalProperties;
	event.Properties.insert(event.Properties.end(), properties.begin(), properties.end());

	RecordEvent(std::move(event));
}

void OpenPanel::Analytics::Identify(const std::string& profile_id, const std::vector<Property>& traits) {
	std::string id = profile_id.size() ? profile_id : m_ProfileId;

	if(id.empty()){
		Log(Verbosity::Error, "Identify: profileId is required (none provided and none set via SetProfileId)");
		return;
	}

	if(profile_id.size())
		m_ProfileId = profile_id;

	Event event;
	event.Type = EventType::Identify;
	event.ProfileId = id;
	event.Properties = traits;

	RecordEvent(std::move(event));
}

void OpenPanel::Analytics::Increment(const std::string& property, double value) {
	if(m_ProfileId.empty()){
		Log(Verbosity::Error, "Increment: profileId is required, call SetProfileId or Identify first");
		return;
	}

	Event event;
	event.Type = EventType::Increment;
	event.ProfileId = m_ProfileId;
	event.IncProperty = property;
	event.IncValue = value;

	RecordEvent(std::move(event));
}

void OpenPanel::Analytics::Decrement(const std::string& property, double value) {
	if(m_ProfileId.empty()){
		Log(Verbosity::Error, "Decrement: profileId is required, call SetProfileId or Identify first");
		return;
	}

	Event event;
	event.Type = EventType::Decrement;
	event.ProfileId = m_ProfileId;
	event.IncProperty = property;
	event.IncValue = value;

	RecordEvent(std::move(event));
}

void OpenPanel::Analytics::RecordEvent(Event&& event) {
	if(event.UserAgent.empty())
		event.UserAgent = m_UserAgent;

	if(m_Provider)
		m_Provider->RecordEvent(std::move(event));
	else
		Log(Verbosity::Error, "RecordEvent: Can't record event '" + event.Name + "' without provider");
}

void OpenPanel::Analytics::Flush() {
	if(m_Provider)
		m_Provider->Flush();
	else
		Log(Verbosity::Warning, "Flush: There is nothing to flush without provider");
}

void OpenPanel::Analytics::SetProfileId(std::string profile_id) {
	m_ProfileId = std::move(profile_id);
}

const std::string& OpenPanel::Analytics::GetProfileId()const {
	return m_ProfileId;
}

void OpenPanel::Analytics::SetGlobalProperty(const std::string& key, std::variant<std::string, float, double, bool> value) {
	for(auto &property : m_GlobalProperties){
		if(property.Key == key){
			property.Value = std::move(value);
			return;
		}
	}

	m_GlobalProperties.push_back(Property{key, std::move(value)});
}

void OpenPanel::Analytics::ClearGlobalProperties() {
	m_GlobalProperties.clear();
}

void OpenPanel::Analytics::SetUserAgent(std::string user_agent) {
	m_UserAgent = std::move(user_agent);
}

void OpenPanel::Analytics::SetLog(Provider::LogFunctionType&& log) {
	m_LogFunction = log;
	if(m_Provider)
		m_Provider->SetLog(std::move(log));
}

std::string OpenPanel::Analytics::GetCurrentTimestamp() const{
	auto now = std::chrono::system_clock::now();
	auto itt = std::chrono::system_clock::to_time_t(now);
	std::ostringstream ss;
	ss << std::put_time(gmtime(&itt), "%FT%TZ");
	return ss.str();
}

void OpenPanel::Analytics::Log(Verbosity verbosity, const std::string& message) {
	if(m_LogFunction)
		m_LogFunction(verbosity, message);
}
