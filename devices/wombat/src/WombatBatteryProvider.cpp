#include "WombatBatteryProvider.h"


#include <kipr/battery/battery.hpp>

using namespace kipr::battery;

const float Wombat::BatteryLevelProvider::batteryLevel() const
{

  
  const float batteryLevel = Battery::powerLevel(m_batteryType);
  float perc = batteryLevel;
  if (perc > 1.0f) perc = 1.0f;
  if (perc < 0.0f) perc = 0.0f;
  return perc;
}

void Wombat::BatteryLevelProvider::setBatteryType(const int type)
{
  m_batteryType = type;
}
