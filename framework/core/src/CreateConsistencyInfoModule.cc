/**************************************************************************
 * basf2 (Belle II Analysis Software Framework)                           *
 * Author: The Belle II Collaboration                                     *
 *                                                                        *
 * See git log for contributors and copyright holders.                    *
 * This file is licensed under LGPL-3.0, see LICENSE.md.                  *
 **************************************************************************/

#include <framework/core/CreateConsistencyInfoModule.h>

using namespace Belle2;

//-----------------------------------------------------------------
//                 Register module
//-----------------------------------------------------------------
REG_MODULE(CreateConsistencyInfo);

//-----------------------------------------------------------------
//                 Implementation
//-----------------------------------------------------------------

CreateConsistencyInfoModule::CreateConsistencyInfoModule() : Module()
{
  setDescription("Internal module used by Path.add_independent_merge_path(). This module checks if events that will be merged are consistent (otherwise events will be skipped later).");

  setPropertyFlags(c_ParallelProcessingCertified);

  addParam("consistencyCheck", m_option,
           "Consistency check to perform on the events to be merged: empty for no check at all, or 'charge'. "
           "With 'charge', the values stored under the key 'charge' in the EventExtraInfo of the two paths are compared; "
           "they must be filled by the user beforehand, typically with the charge of the object (e.g. the B meson) "
           "removed from each event. Without event mixing the two values must be equal (the embedded object replaces "
           "a removed one of the same charge), with event mixing they must differ. Inconsistent pairs of events are skipped.",
           m_option);
  addParam("eventMixing", m_eventMixing,
           "Merge each event of main path with each event of independent path (event mixing).", m_eventMixing);
}

CreateConsistencyInfoModule::~CreateConsistencyInfoModule() = default;

void CreateConsistencyInfoModule::init(const std::string& option, bool eventMixing)
{
  // set the values through the parameters, so that they are marked as set in the steering
  getParam<std::string>("consistencyCheck").setValue(option);
  getParam<bool>("eventMixing").setValue(eventMixing);
}

void CreateConsistencyInfoModule::initialize()
{
  m_mergedEventConsistency.registerInDataStore(DataStore::c_DontWriteOut);
  if (!m_EventExtraInfo_main.isOptional() or !m_EventExtraInfo_indep.isOptional()) {
    B2WARNING("EventExtraInfo does not exist in both paths. Cannot check events for consistency.");
  }

  if (!m_option.empty() && m_option != "charge") {
    B2ERROR("Only available options for consistency check are 'charge' or no check at all.");
  }
}

void CreateConsistencyInfoModule::event()
{
  m_mergedEventConsistency.create();
  m_mergedEventConsistency->setConsistent(true);

  if (m_option == "charge") {
    if (m_EventExtraInfo_main.isValid() && m_EventExtraInfo_indep.isValid()) {
      if (!m_EventExtraInfo_main->hasExtraInfo("charge") || !m_EventExtraInfo_indep->hasExtraInfo("charge")) {
        B2ERROR("No EventExtraInfo 'charge' found.");
        return;
      }
      int charge_main = m_EventExtraInfo_main->getExtraInfo("charge");
      int charge_indep = m_EventExtraInfo_indep->getExtraInfo("charge");
      if (m_eventMixing) {
        // charge of both removed tags has to be opposite
        if (charge_main == charge_indep) {
          m_mergedEventConsistency->setConsistent(false);
        }
      } else {
        // charge of embedded object has to correspond to charge of removed tag
        if (charge_main != charge_indep) {
          m_mergedEventConsistency->setConsistent(false);
        }
      }
    }
  }
}

