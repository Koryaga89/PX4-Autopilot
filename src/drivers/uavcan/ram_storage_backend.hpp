/****************************************************************************
 *
 *   Copyright (c) 2024 PX4 Development Team. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in
 *    the documentation and/or other materials provided with the
 *    distribution.
 * 3. Neither the name PX4 nor the names of its contributors may be
 *    used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING,
 * BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS
 * OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
 * AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
 * ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *
 ****************************************************************************/

#pragma once

#include <uavcan/protocol/dynamic_node_id_server/storage_backend.hpp>
#include <uavcan/protocol/dynamic_node_id_server/event.hpp>
#include <cstring>
#include <cstdlib>

/**
 * RAM-based storage backend for the UAVCAN dynamic node ID server.
 * Uses a malloc'd fixed-size array of key-value pairs instead of filesystem I/O.
 * Data is NOT persistent across reboots.
 */
class RamStorageBackend : public uavcan::dynamic_node_id_server::IStorageBackend
{
	struct KeyValue {
		char key[MaxStringLength + 1];
		char value[MaxStringLength + 1];
		bool used;
	};

	KeyValue *_pairs;

public:
	RamStorageBackend() : _pairs(nullptr) {}

	~RamStorageBackend()
	{
		if (_pairs != nullptr) {
			free(_pairs);
			_pairs = nullptr;
		}
	}

	int init()
	{
		_pairs = static_cast<KeyValue *>(calloc(MaxKeyValuePairs, sizeof(KeyValue)));

		if (_pairs == nullptr) {
			return -1;
		}

		return 0;
	}

	String get(const String &key) const override
	{
		String result;

		if (_pairs == nullptr) {
			return result;
		}

		for (unsigned i = 0; i < MaxKeyValuePairs; i++) {
			if (_pairs[i].used && std::strcmp(_pairs[i].key, key.c_str()) == 0) {
				result = _pairs[i].value;
				break;
			}
		}

		return result;
	}

	void set(const String &key, const String &value) override
	{
		if (_pairs == nullptr) {
			return;
		}

		// Empty value = delete
		if (value.empty()) {
			for (unsigned i = 0; i < MaxKeyValuePairs; i++) {
				if (_pairs[i].used && std::strcmp(_pairs[i].key, key.c_str()) == 0) {
					_pairs[i].used = false;
					break;
				}
			}

			return;
		}

		// Update existing key
		for (unsigned i = 0; i < MaxKeyValuePairs; i++) {
			if (_pairs[i].used && std::strcmp(_pairs[i].key, key.c_str()) == 0) {
				std::strncpy(_pairs[i].value, value.c_str(), MaxStringLength);
				_pairs[i].value[MaxStringLength] = '\0';
				return;
			}
		}

		// Insert into first empty slot
		for (unsigned i = 0; i < MaxKeyValuePairs; i++) {
			if (!_pairs[i].used) {
				std::strncpy(_pairs[i].key, key.c_str(), MaxStringLength);
				_pairs[i].key[MaxStringLength] = '\0';
				std::strncpy(_pairs[i].value, value.c_str(), MaxStringLength);
				_pairs[i].value[MaxStringLength] = '\0';
				_pairs[i].used = true;
				return;
			}
		}
	}
};

/**
 * RAM-based event tracer that logs events via PX4_DEBUG instead of writing to a file.
 */
class RamEventTracer : public uavcan::dynamic_node_id_server::IEventTracer
{
protected:
	void onEvent(uavcan::dynamic_node_id_server::TraceCode code, uavcan::int64_t argument) override
	{
		PX4_DEBUG("UAVCAN DynID event: code=%d arg=%lld", static_cast<int>(code), static_cast<long long>(argument));
	}
};
