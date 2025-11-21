#pragma once

#include <mutex>
#include <string>
#include <atomic>
#include <queue>

#define GVAR        GlobalVariable::GetInstance()

class GlobalVariable
{
private:
    GlobalVariable();
    ~GlobalVariable();

public:
    static GlobalVariable* GetInstance();

private:
    static GlobalVariable*    m_pInstance;
    std::mutex                m_mutex;

public:
    void SetExitFlag(bool bVal);
    bool GetExitFlag();

private:
    std::atomic<bool> m_bExitFlag{ false };
};
