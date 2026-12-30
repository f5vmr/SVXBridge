/*
 * FM network interface between SvxLink and MMDVM-Host.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef FMBRIDGE_H
#define FMBRIDGE_H

#include <memory>

class CConf;

class FMBridge
{
public:
    explicit FMBridge(const CConf& conf);
    ~FMBridge();

    FMBridge(const FMBridge&) = delete;
    FMBridge& operator=(const FMBridge&) = delete;

    bool open();
    void runBridge();
    void close();

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

#endif // FMBRIDGE_H
