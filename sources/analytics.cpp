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

void OpenPanel::Analytics::Track(const std::string& event_name, const std::vector<Property>& properties, const std::string& profile_id, const std::vector<std::string>& groups) {
	Event event;
	event.Type = EventType::Track;
	event.Name = event_name;
	event.TimeStamp = GetCurrentTimestamp();
	event.ProfileId = profile_id;
	event.Groups = groups;

	// Global properties first, then per-call ones so explicit values override.
	event.Properties = m_GlobalProperties;
	event.Properties.insert(event.Properties.end(), properties.begin(), properties.end());

	RecordEvent(std::move(event));
}

void OpenPanel::Analytics::Identify(const std::string& profile_id, const Identity& identity) {
	if(profile_id.empty()){
		Log(Verbosity::Error, "Identify: profileId is required");
		return;
	}

	Event event;
	event.Type = EventType::Identify;
	event.ProfileId = profile_id;
	event.FirstName = identity.FirstName;
	event.LastName = identity.LastName;
	event.Email = identity.Email;
	event.Avatar = identity.Avatar;
	event.Properties = identity.Properties;

	RecordEvent(std::move(event));
}

void OpenPanel::Analytics::Identify(const std::string& profile_id, const std::string& first_name, const std::string& last_name) {
	Identity identity;
	if(first_name.size()) identity.FirstName = first_name;
	if(last_name.size())  identity.LastName = last_name;
	Identify(profile_id, identity);
}

void OpenPanel::Analytics::Identify(const std::string& profile_id, const std::vector<Property>& traits) {
	Identity identity;
	identity.Properties = traits;
	Identify(profile_id, identity);
}

void OpenPanel::Analytics::Increment(const std::string& profile_id, const std::string& property, double value) {
	if(profile_id.empty()){
		Log(Verbosity::Error, "Increment: profileId is required");
		return;
	}

	Event event;
	event.Type = EventType::Increment;
	event.ProfileId = profile_id;
	event.IncProperty = property;
	event.IncValue = value;

	RecordEvent(std::move(event));
}

void OpenPanel::Analytics::Decrement(const std::string& profile_id, const std::string& property, double value) {
	if(profile_id.empty()){
		Log(Verbosity::Error, "Decrement: profileId is required");
		return;
	}

	Event event;
	event.Type = EventType::Decrement;
	event.ProfileId = profile_id;
	event.IncProperty = property;
	event.IncValue = value;

	RecordEvent(std::move(event));
}

void OpenPanel::Analytics::UpsertGroup(const std::string& group_type, const std::string& group_id, const std::string& name, const std::vector<Property>& traits) {
	if(group_id.empty()){
		Log(Verbosity::Error, "UpsertGroup: groupId is required");
		return;
	}

	Event event;
	event.Type = EventType::Group;
	event.GroupType = group_type;
	event.GroupId = group_id;
	event.GroupName = name;
	event.Properties = traits;

	RecordEvent(std::move(event));
}

void OpenPanel::Analytics::AssignGroup(const std::string& profile_id, const std::vector<std::string>& group_ids) {
	if(profile_id.empty()){
		Log(Verbosity::Error, "AssignGroup: profileId is required");
		return;
	}

	Event event;
	event.Type = EventType::AssignGroup;
	event.ProfileId = profile_id;
	event.GroupIds = group_ids;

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
