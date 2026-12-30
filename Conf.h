/*
 *   Copyright (C) 2015-2023,2025,2026 by Jonathan Naylor G4KLX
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

#if !defined(CONF_H)
#define	CONF_H

#include <string>
#include <cstdint>

class CConf
{
public:
	CConf(const std::string& file);
	~CConf();

	bool read();

	// The General section
	bool         getDaemon() const;

	// The Log section
	unsigned int getLogDisplayLevel() const;

	// The MMDVM section
	bool         getFMNetwork() const;
	std::string  getNetworkModemAddress() const;
	unsigned short getNetworkModemPort() const;
	std::string  getNetworkLocalAddress() const;
	unsigned short getNetworkLocalPort() const;
	bool         getNetworkTrace() const;

	// The SVXLink section
	std::string  getSQLPTY() const;
	std::string  getPTTPTY() const;
	std::string  getSVXAddress() const;
	unsigned short getSVXPort() const;
	std::string  getSVXLocalAddress() const;
	unsigned short getSVXLocalPort() const;

	unsigned int getBridgeRxGain() const;
	unsigned int getBridgeTxGain() const;

	int getBridgeSquelch() const;

private:
	std::string m_file;

	bool         m_daemon;

	unsigned int m_logDisplayLevel;

	std::string  m_networkModemAddress;
	unsigned short m_networkModemPort;
	std::string  m_networkLocalAddress;
	unsigned short m_networkLocalPort;
	bool         m_networkTrace;
	bool         m_fmNetwork;
	std::string  m_svxBridgeSVXAddress;
	unsigned short m_svxBridgeSVXPort;
	std::string  m_svxBridgeLocalSVXAddress;
	unsigned short m_svxBridgeLocalSVXPort;

	unsigned int m_svxBridgeRxGain;
	unsigned int m_svxBridgeTxGain;

	int m_svxBridgeSquelch;
	std::string  m_sqlPTY;
	std::string  m_pttPTY;
};

#endif
