/*
 * FM network interface between SvxLink and MMDVM-Host.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "FMBridge.h"
#include "Conf.h"
#include "UDPSocket.h"
#include <cerrno>
#include <liquid/liquid.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>

namespace
{
    using Clock = std::chrono::steady_clock;
    using namespace std::chrono_literals;

    constexpr unsigned int SVX_BLOCK = 1008U;
    constexpr unsigned int INTERP = 6U;
    constexpr unsigned int BUFFER_SIZE = 4096U;
}

struct FMBridge::Impl
{
    explicit Impl(const CConf& conf) :
        modemSocket(conf.getNetworkLocalAddress(),
                    conf.getNetworkLocalPort()),
        svxSocket(conf.getSVXLocalAddress(),
                  conf.getSVXLocalPort()),
        modemAddress(conf.getNetworkModemAddress()),
        modemPort(conf.getNetworkModemPort()),
        svxAddress(conf.getSVXAddress()),
        svxPort(conf.getSVXPort()),
        sqlPath(conf.getSQLPTY()),
        pttPath(conf.getPTTPTY()),

        rxGain(float(conf.getBridgeRxGain()) / 100.0f)
    {
    }

    CUDPSocket modemSocket;
    CUDPSocket svxSocket;

    std::string modemAddress;
    unsigned short modemPort;
    std::string svxAddress;
    unsigned short svxPort;
    std::string sqlPath;
    std::string pttPath;

    sockaddr_storage modemAddr{};
    sockaddr_storage svxAddr{};
    unsigned int modemAddrLen = 0U;
    unsigned int svxAddrLen = 0U;

    rresamp_rrrf upsampler = nullptr;

    float rxGain;
    bool opened = false;
    bool modemAlive = false;
    bool receiving = false;
    bool sqlWanted = false;

    int sqlFd = -1;
    int sqlSent = -1;
    int pttFd = -1;
    bool pttRequested = false;
    Clock::time_point lastPing{};
    Clock::time_point lastRx{};
    Clock::time_point nextPtyOpen{};
    Clock::time_point nextPttOpen{};
    Clock::time_point sqlCloseAt =
        Clock::time_point::max();

    std::array<int16_t, SVX_BLOCK> rxBlock{};
    unsigned int rxPosition = 0U;

    void closeSQL()
    {
        if (sqlFd >= 0) {
            ::close(sqlFd);
            sqlFd = -1;
        }

        sqlSent = -1;
    }
    void closePTT()
    {
        if (pttFd >= 0) {
            ::close(pttFd);
            pttFd = -1;
        }

        pttRequested = false;
    }

    void updatePTT()
    {
        auto now = Clock::now();

        if (pttFd < 0) {
            if (now < nextPttOpen)
                return;

            nextPttOpen = now + 1s;

            pttFd = ::open(pttPath.c_str(),
                           O_RDWR | O_NOCTTY | O_NONBLOCK);

            if (pttFd < 0)
                return;

            struct termios tio{};

            if (::tcgetattr(pttFd, &tio) != 0) {
                closePTT();
                return;
            }

            ::cfmakeraw(&tio);

            if (::tcsetattr(pttFd, TCSANOW, &tio) != 0) {
                closePTT();
                return;
            }

            std::printf("FMBridge: PTT PTY connected\n");
        }

        char commands[64];

        ssize_t count = ::read(
            pttFd, commands, sizeof(commands));

        if (count < 0) {
            if (errno != EAGAIN &&
                errno != EWOULDBLOCK &&
                errno != EINTR)
                closePTT();

            return;
        }

        if (count == 0) {
            closePTT();
            return;
        }

        for (ssize_t i = 0; i < count; ++i) {
            switch (commands[i]) {

            case 'T':
                if (!pttRequested) {
                    pttRequested = true;
                    std::printf("FMBridge: PTT ON\n");
                }
                break;

            case 'R':
                if (pttRequested) {
                    pttRequested = false;
                    std::printf("FMBridge: PTT OFF\n");
                }
                break;

            default:
                break;
            }
        }
    }
    void updateSQL()
    {
        auto now = Clock::now();

        if (sqlFd < 0) {
            if (now < nextPtyOpen)
                return;

            nextPtyOpen = now + 1s;

            sqlFd = ::open(sqlPath.c_str(),
                           O_RDWR | O_NOCTTY | O_NONBLOCK);

            if (sqlFd < 0)
                return;

            struct termios tio{};

            if (::tcgetattr(sqlFd, &tio) != 0) {
                closeSQL();
                return;
            }

            ::cfmakeraw(&tio);

            if (::tcsetattr(sqlFd, TCSANOW, &tio) != 0) {
                closeSQL();
                return;
            }

            sqlSent = -1;

            std::printf("FMBridge: SQL PTY connected\n");
        }

        int wanted = sqlWanted ? 1 : 0;

        if (wanted == sqlSent)
            return;

        char command = sqlWanted ? 'O' : 'Z';

        if (::write(sqlFd, &command, 1) == 1)
            sqlSent = wanted;
        else
            closeSQL();
    }

    void sendSample(float sample)
    {
        float value = std::clamp(
            sample * rxGain, -1.0f, 1.0f);

        rxBlock[rxPosition++] =
            int16_t(std::lround(value * 32767.0f));

        if (rxPosition == SVX_BLOCK) {
            if (sqlSent == 1) {
                svxSocket.write(
                    reinterpret_cast<const unsigned char*>(
                        rxBlock.data()),
                    SVX_BLOCK * sizeof(int16_t),
                    svxAddr,
                    svxAddrLen);
            }

            rxPosition = 0U;
        }
    }

    void convertSample(float sample)
    {
        float output[INTERP]{};

        rresamp_rrrf_execute(
            upsampler, &sample, output);

        for (float value : output)
            sendSample(value);
    }

    void startReceive()
    {
        if (receiving)
            return;

        rresamp_rrrf_reset(upsampler);

        rxPosition = 0U;
        receiving = true;
        sqlWanted = true;
        lastRx = Clock::now();
        sqlCloseAt = Clock::time_point::max();

        updateSQL();

        std::printf("FMBridge: FM receive started\n");
    }

    void endReceive()
    {
        if (!receiving)
            return;

        // Flush the resampler and final UDP audio block.
        for (unsigned int i = 0; i < 24U; ++i)
            convertSample(0.0f);

        while (rxPosition != 0U)
            sendSample(0.0f);

        receiving = false;

        // Permit SvxLink to consume the final audio block
        // before signalling squelch closed.
        sqlCloseAt = Clock::now() + 60ms;

        std::printf("FMBridge: FM receive ended\n");
    }

    void processModem()
    {
        unsigned char buffer[BUFFER_SIZE];
        sockaddr_storage source{};
        unsigned int sourceLen = 0U;

        // Drain pending datagrams without monopolising
        // the main processing loop.
        for (unsigned int packet = 0U; packet < 32U; ++packet) {

            int length = modemSocket.read(
                buffer, sizeof(buffer), source, sourceLen);

            if (length <= 0)
                break;

            if (!CUDPSocket::match(source, modemAddr))
                continue;

            if (length < 3)
                continue;

            if (std::memcmp(buffer, "FMP", 3U) == 0) {
                if (!modemAlive)
                    std::printf("FMBridge: MMDVM-Host online\n");

                modemAlive = true;
                lastPing = Clock::now();
            }
            else if (std::memcmp(buffer, "FMS", 3U) == 0) {
                startReceive();
            }
            else if (std::memcmp(buffer, "FMD", 3U) == 0) {

                if (length <= 3 || ((length - 3) % 2) != 0)
                    continue;

                startReceive();
                lastRx = Clock::now();

                for (int i = 3; i + 1 < length; i += 2) {

                    int sample = int(buffer[i]) |
                                 (int(buffer[i + 1]) << 8);

                    if (sample >= 32768)
                        sample -= 65536;

                    convertSample(float(sample) / 32768.0f);
                }
            }
            else if (std::memcmp(buffer, "FME", 3U) == 0) {
                endReceive();
            }
        }
    }

    void processTimers()
    {
        auto now = Clock::now();

        if (receiving && now - lastRx > 500ms)
            endReceive();

        if (now >= sqlCloseAt) {
            sqlWanted = false;
            sqlCloseAt = Clock::time_point::max();
        }

        if (modemAlive && now - lastPing > 15s) {
            modemAlive = false;
            endReceive();

            std::printf(
                "FMBridge: MMDVM-Host keepalive lost\n");
        }

        updateSQL();
    }
};

FMBridge::FMBridge(const CConf& conf) :
    m_impl(std::make_unique<Impl>(conf))
{
}

FMBridge::~FMBridge()
{
    close();
}

bool FMBridge::open()
{
    auto& p = *m_impl;

    if (p.opened)
        return true;

    if (CUDPSocket::lookup(
            p.modemAddress, p.modemPort,
            p.modemAddr, p.modemAddrLen) != 0)
        return false;

    if (CUDPSocket::lookup(
            p.svxAddress, p.svxPort,
            p.svxAddr, p.svxAddrLen) != 0)
        return false;

    if (!p.modemSocket.open(p.modemAddr)) {
        close();
        return false;
    }

    if (!p.svxSocket.open(p.svxAddr)) {
        close();
        return false;
    }

    p.upsampler = rresamp_rrrf_create_kaiser(
        6U, 1U, 24U, 0.16f, 60.0f);

    if (!p.upsampler) {
        close();
        return false;
    }

    p.opened = true;

    std::printf(
        "FMBridge: MMDVM FM receive interface started\n");

    return true;
}

void FMBridge::runBridge()
{
    auto& p = *m_impl;

    if (!p.opened)
        return;

    p.updatePTT();
    p.processModem();
    p.processTimers();

    // Receive-only development stage:
    // discard outgoing SvxLink audio.
    unsigned char buffer[BUFFER_SIZE];
    sockaddr_storage source{};
    unsigned int sourceLen = 0U;

    for (unsigned int i = 0U; i < 32U; ++i) {
        if (p.svxSocket.read(
                buffer, sizeof(buffer),
                source, sourceLen) <= 0)
            break;
    }
}

void FMBridge::close()
{
    auto& p = *m_impl;

    if (p.sqlFd >= 0) {
        char command = 'Z';
        ::write(p.sqlFd, &command, 1);
    }

    p.closeSQL();
    p.closePTT();
    p.modemSocket.close();
    p.svxSocket.close();

    if (p.upsampler) {
        rresamp_rrrf_destroy(p.upsampler);
        p.upsampler = nullptr;
    }

    p.opened = false;
}
