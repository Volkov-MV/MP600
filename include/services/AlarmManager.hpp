#pragma once

#include "runtime/RuntimeDatabase.hpp"

class AlarmManager
{
public:

    void Evaluate(RuntimeDatabase& runtime);

private:

    bool tempAlarmActive_ = false;

    bool speedAlarmActive_ = false;
};
