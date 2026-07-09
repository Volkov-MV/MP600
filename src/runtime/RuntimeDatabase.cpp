#include "runtime/RuntimeDatabase.hpp"

RuntimeDatabase::RuntimeDatabase() :
    mutex_(nullptr)
{
}

RuntimeDatabase::~RuntimeDatabase()
{
    if (mutex_ != nullptr)
    {
        vSemaphoreDelete(mutex_);
    }
}

bool RuntimeDatabase::Initialize()
{
    mutex_ = xSemaphoreCreateMutex();

    return (mutex_ != nullptr);
}

void RuntimeDatabase::Lock()
{
    if (mutex_ != nullptr)
    {
        xSemaphoreTake(mutex_, portMAX_DELAY);
    }
}

void RuntimeDatabase::Unlock()
{
    if (mutex_ != nullptr)
    {
        xSemaphoreGive(mutex_);
    }
}