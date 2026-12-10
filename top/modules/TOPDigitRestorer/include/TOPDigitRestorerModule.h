/**************************************************************************
 * basf2 (Belle II Analysis Software Framework)                           *
 * Author: The Belle II Collaboration                                     *
 *                                                                        *
 * See git log for contributors and copyright holders.                    *
 * This file is licensed under LGPL-3.0, see LICENSE.md.                  *
 **************************************************************************/

#pragma once

#include <framework/core/Module.h>
#include <framework/datastore/StoreArray.h>
#include <framework/datastore/StoreObjPtr.h>
#include <top/dataobjects/TOPDigit.h>
#include <top/dataobjects/TOPRecBunch.h>


namespace Belle2 {

  /**
   * Reverts changes made by TOPBunchFinder to TOPDigits.
   * Used in add_cdst_output in case of Monte Carlo (see gitlab issue #11868).
   */
  class TOPDigitRestorerModule : public Module {

  public:

    /**
     * Constructor
     */
    TOPDigitRestorerModule();

    /**
     * Initialize the Module.
     * This method is called at the beginning of data processing.
     */
    virtual void initialize() override;

    /**
     * Event processor.
     */
    virtual void event() override;

  private:

    StoreArray<TOPDigit> m_topDigits; /**< collection of TOP digits */
    StoreObjPtr<TOPRecBunch> m_recBunch; /**< reconstructed bunch */

  };

} // Belle2 namespace

