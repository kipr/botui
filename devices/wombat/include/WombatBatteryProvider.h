#ifndef _WALLABY_BATTERY_PROVIDER_H
#define _WALLABY_BATTERY_PROVIDER_H

#include "BatteryLevelProvider.h"

#include <QString>

namespace Wombat
{
  class BatteryLevelProvider : public ::BatteryLevelProvider
  {
  public:
    virtual const float batteryLevel() const;
    
    void setBatteryType(const int type);
    
  private:
    int m_batteryType;
  };
}

#endif