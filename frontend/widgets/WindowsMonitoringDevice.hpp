#pragma once

#include <obs.h>
#include <util/config-file.h>
#include <util/windows/device-enum.h>

#include <cstring>
#include <string>
#include <vector>

namespace OBSMonitoring {
struct Endpoint {
	std::string name;
	std::string id;
};

using Endpoints = std::vector<Endpoint>;
using Lookup = decltype(&get_audio_device_ids);

inline bool Collect(void *data, const char *name, const char *id)
{
	if (id && *id)
		static_cast<Endpoints *>(data)->push_back({name ? name : "", id});
	return true;
}

inline const Endpoint *FindUniqueName(const Endpoints &active, const char *name)
{
	if (!name || !*name)
		return nullptr;

	const Endpoint *match = nullptr;
	for (const auto &endpoint : active) {
		if (endpoint.name != name)
			continue;
		if (match)
			return nullptr;
		match = &endpoint;
	}
	return match;
}

// GetDevice can succeed for an unplugged endpoint. Only accept a resolved ID
// that also occurs in the active playback endpoint list.
inline bool TryEndpoint(config_t *config, const Endpoints &active, const char *id, Lookup lookup)
{
	if (!id || !*id)
		return false;

	char *resolved = nullptr;
	char *stable = nullptr;
	bool found = false;
	if (lookup(id, nullptr, &resolved, &stable)) {
		for (const auto &endpoint : active) {
			if (_stricmp(endpoint.id.c_str(), resolved) != 0)
				continue;

			config_set_string(config, "Audio", "MonitoringDeviceId", endpoint.id.c_str());
			config_set_string(config, "Audio", "MonitoringDeviceStableId", stable ? stable : "");
			found = true;
			break;
		}
	}
	bfree(stable);
	bfree(resolved);
	return found;
}

inline void Resolve(config_t *config, decltype(&obs_enum_audio_monitoring_devices) enumerate, Lookup lookup)
{
	const char *id = config_get_string(config, "Audio", "MonitoringDeviceId");
	if (!id || !*id || strcmp(id, "default") == 0)
		return;

	Endpoints active;
	enumerate(Collect, &active);
	if (active.empty() || TryEndpoint(config, active, id, lookup))
		return;

	const char *stable = config_get_string(config, "Audio", "MonitoringDeviceStableId");
	if (TryEndpoint(config, active, stable, lookup))
		return;

	// Older profiles have no stable ID. Never guess between duplicate names
	// or redirect private monitor audio to an unrelated default device.
	const char *name = config_get_string(config, "Audio", "MonitoringDeviceName");
	const auto *match = FindUniqueName(active, name);
	if (match && TryEndpoint(config, active, match->id.c_str(), lookup))
		blog(LOG_INFO, "Recovered audio monitoring device by unique active endpoint name");
}
} // namespace OBSMonitoring

inline void ResolveMonitoringDevice(config_t *config)
{
	OBSMonitoring::Resolve(config, obs_enum_audio_monitoring_devices, get_audio_device_ids);
}
