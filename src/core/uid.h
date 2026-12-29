#pragma once

namespace glsim {

struct UID {
	uint64_t value;

	UID();
	UID(const uint64_t& uid);
	UID(uint64_t&& uuid);
	UID(const UID&) = default;

	UID& operator=(const UID& other);
	UID& operator=(UID&& other);

	UID& operator=(const uint64_t& other);
	UID& operator=(uint64_t&& other);

	bool is_valid() const { return value != 0; }

	operator uint64_t() const { return value; }
};

inline const UID INVALID_UID = 0;

} //namespace glsim

namespace std {
template <> struct hash<glsim::UID> {
	size_t operator()(const glsim::UID& uuid) const { return (uint64_t)uuid; }
};
} //namespace std
