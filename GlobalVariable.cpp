#include <iostream>
#include <QTime>
#include "GlobalVariable.h"

GlobalVariable* GlobalVariable::m_pInstance = nullptr;

GlobalVariable::GlobalVariable():
    m_bExitFlag(false)
{

}

GlobalVariable::~GlobalVariable()
{
    if (m_pInstance != nullptr)
    {
        delete m_pInstance;
    }
}

GlobalVariable* GlobalVariable::GetInstance()
{
    if (m_pInstance == nullptr)
    {
        m_pInstance = new GlobalVariable();
    }
    return m_pInstance;
}

void GlobalVariable::SetExitFlag(bool bVal)
{
    m_bExitFlag = bVal;
}
bool GlobalVariable::GetExitFlag()
{
    return m_bExitFlag;
}

