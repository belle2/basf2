/**************************************************************************
 * basf2 (Belle II Analysis Software Framework)                           *
 * Author: The Belle II Collaboration                                     *
 *                                                                        *
 * See git log for contributors and copyright holders.                    *
 * This file is licensed under LGPL-3.0, see LICENSE.md.                  *
 **************************************************************************/

#include <top/modules/TOPDigitRestorer/TOPDigitRestorerModule.h>

using namespace std;

namespace Belle2 {

  //-----------------------------------------------------------------
  ///                 Register module
  //-----------------------------------------------------------------

  REG_MODULE(TOPDigitRestorer);

  //-----------------------------------------------------------------
  //                 Implementation
  //-----------------------------------------------------------------

  TOPDigitRestorerModule::TOPDigitRestorerModule() : Module()

  {
    // set module description
    setDescription("Module reverts changes made by TOPBunchFinder to TOPDigits. Used in add_cdst_output in case of Monte Carlo.");
    setPropertyFlags(c_ParallelProcessingCertified);
  }

  void TOPDigitRestorerModule::initialize()
  {
    m_topDigits.isOptional();
    m_recBunch.isOptional();
  }

  void TOPDigitRestorerModule::event()
  {
    if (not m_recBunch.isValid()) return;
    if (not m_recBunch->isReconstructed()) return;

    double bunchTime = m_recBunch->getTime();
    double runningOffset = m_recBunch->getAverageOffset();
    double runningError = m_recBunch->getAverageOffsetError();
    for (auto& digit : m_topDigits) {
      if (digit.hasStatus(TOPDigit::c_EventT0Subtracted)) {
        digit.subtractT0(-bunchTime);
        digit.removeStatus(TOPDigit::c_EventT0Subtracted);
      }
      if (digit.hasStatus(TOPDigit::c_BunchOffsetSubtracted)) { // this status is set only if TOPBunchFinder runs in HLT mode
        digit.subtractT0(-runningOffset);
        double err = digit.getTimeError();
        double deltaErrSq = err * err - runningError * runningError;
        digit.setTimeError(sqrt(std::max(deltaErrSq, 0.0)));
        digit.removeStatus(TOPDigit::c_BunchOffsetSubtracted);
      }
    }

  }

} // end Belle2 namespace

