/*
 *   Copyright (C) 2015-2023,2025,2026 by Jonathan Naylor G4KLX
 *   Copyright (C) 2026 by Adrian Musceac YO8RZZ
 *
 *   This program is free software; you can redistribute it and/or modify
 *   it under the terms of the GNU General Public License as published by
 *   the Free Software Foundation; either version 2 of the License, or
 *   (at your option) any later version.
 *
 *   This program is distributed in the hope that it will be useful,
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *   GNU General Public License for more details.
 *
 *   You should have received a copy of the GNU General Public License
 *   along with this program; if not, write to the Free Software
 *   Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
 */
#include "Conf.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cctype>

const int BUFFER_SIZE = 500;

enum class SECTION {
	NONE,
	GENERAL,
	LOG,
	MQTT,
	MMDVM,
	SVXLink
};

CConf::CConf(const std::string& file) :
m_file(file),
m_daemon(false),
m_networkModemAddress("127.0.0.1"),
m_networkModemPort(48100U),
m_networkLocalAddress("127.0.0.1"),
m_networkLocalPort(48200U),
m_networkTrace(false),
m_fmNetwork(false),
m_svxBridgeSVXAddress("127.0.0.1"),
m_svxBridgeSVXPort(4937U),
m_svxBridgeLocalSVXAddress("127.0.0.1"),
m_svxBridgeLocalSVXPort(4938U),
m_svxBridgeRxGain(1000),
m_svxBridgeTxGain(10),
m_svxBridgeSquelch(-100),
m_sqlPTY("/dev/shm/mmdvm_sql"),
m_pttPTY("/dev/shm/mmdvm_ptt")
{
}

CConf::~CConf()
{
}

bool CConf::read()
{
	FILE* fp = ::fopen(m_file.c_str(), "rt");
	if (fp == nullptr) {
		::fprintf(stderr, "Couldn't open the .ini file - %s\n", m_file.c_str());
		return false;
	}

	SECTION section = SECTION::NONE;

	char buffer[BUFFER_SIZE];
	while (::fgets(buffer, BUFFER_SIZE, fp) != nullptr) {
		if (buffer[0U] == '#')
			continue;

		if (buffer[0U] == '[') {
			if (::strncmp(buffer, "[General]", 9U) == 0)
				section = SECTION::GENERAL;
			else if (::strncmp(buffer, "[Log]", 5U) == 0)
				section = SECTION::LOG;
			else if (::strncmp(buffer, "[MMDVM-Multi]", 13U) == 0) {
			    section = SECTION::MMDVM;
			    m_fmNetwork = false;
			}
			else if (::strncmp(buffer, "[MMDVM-Host]", 12U) == 0) {
			    section = SECTION::MMDVM;
			    m_fmNetwork = true;
			}
			else if (::strncmp(buffer, "[SVXLink]", 9U) == 0)
				section = SECTION::SVXLink;
			else
				section = SECTION::NONE;

			continue;
		}

		char* key = ::strtok(buffer, " \t=\r\n");
		if (key == nullptr)
			continue;

		char* value = ::strtok(nullptr, "\r\n");
		if (value == nullptr)
			continue;

		// Remove quotes from the value
		size_t len = ::strlen(value);
		if (len > 1U && *value == '"' && value[len - 1U] == '"') {
			value[len - 1U] = '\0';
			value++;
		} else {
			char *p;

			// if value is not quoted, remove after # (to make comment)
			if ((p = strchr(value, '#')) != nullptr)
				*p = '\0';

			// remove trailing tab/space
			for (p = value + strlen(value) - 1U; p >= value && (*p == '\t' || *p == ' '); p--)
				*p = '\0';
		}

		if (section == SECTION::GENERAL) {
			if (::strcmp(key, "Daemon") == 0)
				m_daemon = ::atoi(value) == 1;
		} else if (section == SECTION::LOG) {
			if (::strcmp(key, "DisplayLevel") == 0)
				m_logDisplayLevel = (unsigned int)::atoi(value);
		} else if (section == SECTION::MMDVM) {
			if (::strcmp(key, "ModemAddress") == 0)
				m_networkModemAddress = value;
			else if (::strcmp(key, "ModemPort") == 0)
				m_networkModemPort = (unsigned short)::atoi(value);
			else if (::strcmp(key, "LocalAddress") == 0)
				m_networkLocalAddress = value;
			else if (::strcmp(key, "LocalPort") == 0)
				m_networkLocalPort = (unsigned short)::atoi(value);
			else if (::strcmp(key, "Trace") == 0)
				m_networkTrace = ::atoi(value) == 1;
		} else if (section == SECTION::SVXLink) {
			if (::strcmp(key, "SVXAddress") == 0)
				m_svxBridgeSVXAddress = value;
			else if (::strcmp(key, "SVXPort") == 0)
				m_svxBridgeSVXPort = (unsigned short)::atoi(value);
			else if (::strcmp(key, "LocalSVXAddress") == 0)
				m_svxBridgeLocalSVXAddress = value;
			else if (::strcmp(key, "LocalSVXPort") == 0)
				m_svxBridgeLocalSVXPort = (unsigned short)::atoi(value);
			else if (::strcmp(key, "RxGain") == 0)
				m_svxBridgeRxGain = (unsigned int)::atoi(value);
			else if (::strcmp(key, "TxGain") == 0)
				m_svxBridgeTxGain = (unsigned int)::atoi(value);
			else if (::strcmp(key, "Squelch") == 0)
				m_svxBridgeSquelch = ::atoi(value);
			else if (::strcmp(key, "SQLPTY") == 0)
				m_sqlPTY = value;
			else if (::strcmp(key, "PTTPTY") == 0)
				m_pttPTY = value;
			else if (::strcmp(key, "Trace") == 0)
				m_networkTrace = ::atoi(value) == 1;
		}
	}

	::fclose(fp);

	return true;
}

bool CConf::getDaemon() const
{
	return m_daemon;
}

std::string CConf::getNetworkModemAddress() const
{
	return m_networkModemAddress;
}

unsigned short CConf::getNetworkModemPort() const
{
	return m_networkModemPort;
}

std::string CConf::getNetworkLocalAddress() const
{
	return m_networkLocalAddress;
}

unsigned short CConf::getNetworkLocalPort() const
{
	return m_networkLocalPort;
}

bool CConf::getNetworkTrace() const
{
	return m_networkTrace;
}

std::string CConf::getSVXAddress() const
{
	return m_svxBridgeSVXAddress;
}

unsigned short CConf::getSVXPort() const
{
	return m_svxBridgeSVXPort;
}

std::string CConf::getSVXLocalAddress() const
{
	return m_svxBridgeLocalSVXAddress;
}

unsigned short CConf::getSVXLocalPort() const
{
	return m_svxBridgeLocalSVXPort;
}

unsigned int CConf::getBridgeRxGain() const
{
	return m_svxBridgeRxGain;
}

unsigned int CConf::getBridgeTxGain() const
{
	return m_svxBridgeTxGain;
}

int CConf::getBridgeSquelch() const
{
  return m_svxBridgeSquelch;
}

bool CConf::getFMNetwork() const
{
    return m_fmNetwork;
}

std::string CConf::getSQLPTY() const
{
    return m_sqlPTY;
}

std::string CConf::getPTTPTY() const
{
    return m_pttPTY;
}
