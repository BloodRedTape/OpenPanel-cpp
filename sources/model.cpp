#include "openpanel/model.hpp"
#include <sstream>
#include <iomanip>
#include <cassert>

namespace {
	std::string EscapeJsonString(const std::string& input) {
		std::ostringstream escaped;
		for (char c : input) {
			switch (c) {
				case '"':  escaped << "\\\""; break;
				case '\\': escaped << "\\\\"; break;
				case '\b': escaped << "\\b";  break;
				case '\f': escaped << "\\f";  break;
				case '\n': escaped << "\\n";  break;
				case '\r': escaped << "\\r";  break;
				case '\t': escaped << "\\t";  break;
				default:
					if (c >= 0 && c < 0x20) {
						escaped << "\\u" << std::hex << std::setw(4) << std::setfill('0') << static_cast<unsigned char>(c);
					} else {
						escaped << c;
					}
					break;
			}
		}
		return escaped.str();
	}

	std::string FormatNumber(double value) {
		std::ostringstream ss;
		ss << std::fixed << std::setprecision(15) << value;
		std::string result = ss.str();

		result.erase(result.find_last_not_of('0') + 1, std::string::npos);
		result.erase(result.find_last_not_of('.') + 1, std::string::npos);

		return result;
	}

	class JsonBuilder {
		std::ostringstream m_Stream;

	public:
		JsonBuilder& StartObject() {
			m_Stream << "{";
			return *this;
		}

		JsonBuilder& EndObject() {
			m_Stream << "}";
			return *this;
		}

		JsonBuilder& StartArray() {
			m_Stream << "[";
			return *this;
		}

		JsonBuilder& EndArray() {
			m_Stream << "]";
			return *this;
		}

		JsonBuilder& AddSeparator() {
			m_Stream << ",";
			return *this;
		}

		JsonBuilder& AddField(const std::string& key, const std::string& value) {
			m_Stream << "\"" << key << "\":\"" << EscapeJsonString(value) << "\"";
			return *this;
		}

		JsonBuilder& AddField(const std::string& key, bool value) {
			m_Stream << "\"" << key << "\":" << (value ? "true" : "false");
			return *this;
		}

		JsonBuilder& AddField(const std::string& key, double value) {
			m_Stream << "\"" << key << "\":" << FormatNumber(value);
			return *this;
		}

		JsonBuilder& AddKey(const std::string& key) {
			m_Stream << "\"" << key << "\":";
			return *this;
		}

		JsonBuilder& AddString(const std::string& value) {
			m_Stream << "\"" << EscapeJsonString(value) << "\"";
			return *this;
		}

		std::string ToString() const {
			return m_Stream.str();
		}
	};

	void WritePropertyValue(JsonBuilder& builder, const OpenPanel::Property& property) {
		if (const std::string* value = std::get_if<std::string>(&property.Value))
			builder.AddField(property.Key, *value);
		else if (const float* value = std::get_if<float>(&property.Value))
			builder.AddField(property.Key, static_cast<double>(*value));
		else if (const double* value = std::get_if<double>(&property.Value))
			builder.AddField(property.Key, *value);
		else if (const bool* value = std::get_if<bool>(&property.Value))
			builder.AddField(property.Key, *value);
	}

	// OpenPanel keeps profileId / properties / groups inside the per-type payload.
	// For track, profileId and groups live alongside the free-form props.
	void WriteTrackPayload(JsonBuilder& builder, const OpenPanel::Event& event) {
		builder.StartObject()
			.AddField("name", event.Name);

		if (event.TimeStamp.size())
			builder.AddSeparator().AddField("timestamp", event.TimeStamp);

		if (event.ProfileId.size())
			builder.AddSeparator().AddField("profileId", event.ProfileId);

		if (event.Groups.size()) {
			builder.AddSeparator().AddKey("groups").StartArray();
			for (std::size_t i = 0; i < event.Groups.size(); ++i) {
				builder.AddString(event.Groups[i]);
				if (i + 1 < event.Groups.size()) builder.AddSeparator();
			}
			builder.EndArray();
		}

		builder.AddSeparator().AddKey("properties").StartObject();
		for (std::size_t i = 0; i < event.Properties.size(); ++i) {
			WritePropertyValue(builder, event.Properties[i]);
			if (i + 1 < event.Properties.size()) builder.AddSeparator();
		}
		builder.EndObject();

		builder.EndObject();
	}

	void WriteIdentifyPayload(JsonBuilder& builder, const OpenPanel::Event& event) {
		builder.StartObject()
			.AddField("profileId", event.ProfileId);

		if (event.FirstName) builder.AddSeparator().AddField("firstName", *event.FirstName);
		if (event.LastName)  builder.AddSeparator().AddField("lastName", *event.LastName);
		if (event.Email)     builder.AddSeparator().AddField("email", *event.Email);
		if (event.Avatar)    builder.AddSeparator().AddField("avatar", *event.Avatar);

		builder.AddSeparator().AddKey("properties").StartObject();
		for (std::size_t i = 0; i < event.Properties.size(); ++i) {
			WritePropertyValue(builder, event.Properties[i]);
			if (i + 1 < event.Properties.size()) builder.AddSeparator();
		}
		builder.EndObject();

		builder.EndObject();
	}

	void WriteIncrementPayload(JsonBuilder& builder, const OpenPanel::Event& event) {
		builder.StartObject()
			.AddField("profileId", event.ProfileId)
			.AddSeparator()
			.AddField("property", event.IncProperty)
			.AddSeparator()
			.AddField("value", event.IncValue)
			.EndObject();
	}

	void WriteGroupPayload(JsonBuilder& builder, const OpenPanel::Event& event) {
		// OpenPanel requires id, type and name to all be non-empty.
		builder.StartObject()
			.AddField("type", event.GroupType)
			.AddSeparator()
			.AddField("id", event.GroupId)
			.AddSeparator()
			.AddField("name", event.GroupName);

		builder.AddSeparator().AddKey("properties").StartObject();
		for (std::size_t i = 0; i < event.Properties.size(); ++i) {
			WritePropertyValue(builder, event.Properties[i]);
			if (i + 1 < event.Properties.size()) builder.AddSeparator();
		}
		builder.EndObject();

		builder.EndObject();
	}

	void WriteAssignGroupPayload(JsonBuilder& builder, const OpenPanel::Event& event) {
		builder.StartObject()
			.AddField("profileId", event.ProfileId)
			.AddSeparator()
			.AddKey("groupIds").StartArray();
		for (std::size_t i = 0; i < event.GroupIds.size(); ++i) {
			builder.AddString(event.GroupIds[i]);
			if (i + 1 < event.GroupIds.size()) builder.AddSeparator();
		}
		builder.EndArray().EndObject();
	}
}

const char* OpenPanel::ToString(EventType type) {
	switch (type) {
	case EventType::Track:       return "track";
	case EventType::Identify:    return "identify";
	case EventType::Increment:   return "increment";
	case EventType::Decrement:   return "decrement";
	case EventType::Group:       return "group";
	case EventType::AssignGroup: return "assign_group";
	}

	assert(false);
	return "track";
}

std::string OpenPanel::Event::ToJson() const {
	JsonBuilder builder;

	builder.StartObject()
		.AddField("type", std::string(ToString(Type)))
		.AddSeparator()
		.AddKey("payload");

	switch (Type) {
	case EventType::Track:       WriteTrackPayload(builder, *this); break;
	case EventType::Identify:    WriteIdentifyPayload(builder, *this); break;
	case EventType::Increment:
	case EventType::Decrement:   WriteIncrementPayload(builder, *this); break;
	case EventType::Group:       WriteGroupPayload(builder, *this); break;
	case EventType::AssignGroup: WriteAssignGroupPayload(builder, *this); break;
	}

	builder.EndObject();

	return builder.ToString();
}
